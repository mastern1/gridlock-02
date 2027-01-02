// The city is cut into tiles. Worker threads build a tile's mesh, solids, grindable edges and props with a Kit.
// The methods are spread over the kit_*, city_*, west_*, east_*, jersey_* files, central_park.cpp, park_places.cpp, bridge.cpp and waterfront.cpp.
#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <utility>
#include <vector>

#include "core/math.h"
#include "map/map.h"
#include "paint/canvas.h"
#include "render/environment.h"
#include "render/gpu.h"
#include "render/mesh.h"
#include "world/world_types.h"

inline const float LAP = .015f;  // what laps over a corner stands this far in front of it; in the same plane the two would show through each other

struct Kit {
  Mesh mesh, glass;
  std::vector<Solid> sol;
  std::vector<Rail> rails;
  std::vector<Emitter> emit;
  std::vector<Light> lights;
  std::vector<Prop> props;
  vec3 fountain{-17, 0, 18.5f};
  float fountainR = 3.7f, fountainY = .42f;

  // ---- collision ----
  int solid(SolidType t, vec3 c, vec3 h, float yaw, float y0, float ya, float yb, int surf, bool thin = false);
  int solidBox(vec3 lo, vec3 hi, int surf, bool thin = false);
  // Prism over a convex outline on the map (x, z), any winding, up to six corners.
  int solidPoly(const Poly &p, float y0, float y1, int surf, bool thin = false);
  // While a tile is being built only its own solids and the land exist.
  Ground ground(float x, float z, float yMax) const;
  Rail &rail(std::vector<vec3> p, int surf, const char *name, bool closed = false);

  void edges();  // work out which rails are the edge of a ledge, and how wide its top is
  // Lifts fixtures out of the pavement and drops the ones that ended up inside a wall, under a low deck or on top of their double.
  void settle();

  // ---- small building blocks ----
  MB mb() { return MB(&mesh); }
  void slab(vec3 lo, vec3 hi, Finish s, int surf, bool thin = false);
  // Axis-aligned ledge: chamfered block whose long top edges can be ground.
  void ledge(vec3 lo, vec3 hi, Finish s, int surf, const char *name, Finish cap, bool capMetal = true);
  void pipeRail(vec3 a, vec3 b, float r, Finish s, const char *name, float postEvery, bool square = false);
  void sign(vec3 a, vec3 r, vec3 u, vec4 uv, float emis = 0, vec3 tint = {1, 1, 1}, bool opaque = false);

  // A fixture that can be hit: drawn as an instance of its prototype. y is the ground it stands on.
  void prop(int kind, vec3 p, float yaw = 0);

  // ---- shape helpers ----
  using Fuv = std::function<vec3(float, float)>;
  // Smooth surface sampled from f(u,v) over the unit square, normals from finite differences; r maps u,v to texture space.
  static void patch(MB &m, int nu, int nv, const Fuv &f, vec4 r = {0, 0, 1, 1});
  // Revolved profile: p = (radius, height along d). Repeat a point to keep an edge hard.
  static void lathe(MB &m, vec3 c, vec3 d, const std::vector<vec2> &p, int seg);
  static void decal(MB &m, vec3 a, vec3 r, vec3 u, vec4 uv, float emis = 0, vec3 tint = {1, 1, 1});
  static void doormat(MB &m, float x0, float x1, float z0, float z1);  // ribbed rubber mat lying on y = 0
  static float tab(const std::vector<vec2> &t, float x);

  inline static vec4 tPolice, tTaxi, tPlate, tMail, tNews[4], tPay, tOneWay, tMetro, tBus, tAds[8], tTags[8], tPosters[12], tMural, tGraf, tGhost[3], tBoard,
      tHot, tWork, tMenu, tCabDoor, tPoliceDoor, tVan, tTruck, tBlade[8], tPole[2], tBanner, tBanner2, tDock, tSteel, tFlag, tDJ, tShuttle, tChalk[2], tCrown,
      tFresh, tMeter, tCD, tHydro;
  static vec3 mix3(unsigned a, unsigned b, float t) { return lerp(rgb(a), rgb(b), t); }
  static unsigned hex(vec3 c) { return (unsigned)(sat(c.x) * 255) << 16 | (unsigned)(sat(c.y) * 255) << 8 | (unsigned)(sat(c.z) * 255); }
  static void banded(Paint &p, const char *s, const char *font, float size, float x, float y, unsigned lo, unsigned hi, float maxW, float rot,
                     int n = 14);  // lettering with a vertical colour fade
  static void star(Paint &p, unsigned c, float x, float y, float r, int n = 5, float in = .42f, float rot = PI / 2);
  // Old wall paint: mortar lines show through and whole bricks have shed their colour. nx, ny = bricks across, courses up.
  static void weather(Paint &p, int nx, int ny, int seed, float amt);
  // Signs collected and packed tightly, tallest first, into whole sheets of the atlas. A painting function runs once to measure, once per sheet to paint, and
  // once more to hand out the UVs.
  struct Sheet {
    struct Item {
      int w, h, page, x, y;
    };
    static const int W = 2040;
    std::vector<Item> it;
    std::vector<int> high;
    std::vector<vec4> uv;
    size_t k = 0;
    int pass = -1;
    Paint *to = nullptr;
    vec4 add(int w, int h, const std::function<void(Paint &)> &fn);
    void layout(int first);  // first: rows left on the atlas page in use
  };
  void pack(void (Kit::*paint)(Sheet &));
  void paintProps() { pack(&Kit::props_); }
  void props_(Sheet &A);
  // Its parts, in the order their pictures go onto the sheet.
  static void paintGhosts(Sheet &A);  // faded advertisements on brick walls
  static void paintMural(Sheet &A);
  static void paintGraffiti(Sheet &A);
  static void paintTallSigns(Sheet &A);  // roller gate, bus shelter, blade signs, lamp post banners, steel doors
  static void paintAds(Sheet &A);
  static void paintPosters(Sheet &A);
  static void paintFlagAndChalk(Sheet &A);  // the flag, chalk on the ground, tags on walls
  static void paintStreetSigns(Sheet &A);   // skateboard, news boxes, notices, the DJ's table
  static void paintBanners(Sheet &A);       // sides of van and truck, banners across the street
  static void paintLabels(Sheet &A);        // small lettering on mailbox, subway, carts, cars, meters

  // ---- street furniture (local frame: +x forward, +z right, y up) ----
  void lamp(float x, float z, float yaw);
  void hydrant(float x, float z, float yaw);
  void mailbox(float x, float z, float yaw);
  void newsbox(float x, float z, float yaw, int k);
  void trash(float x, float z);
  void payphone(float x, float z, float yaw);
  void bench(float x, float z, float yaw, const char *name = "Park Bench");
  void picnic(float x, float z, float yaw);
  void tree(float x, float z, float h, unsigned leaf, int seed, bool pit = true, int leaves = 620);
  void planter(vec3 lo, vec3 hi, const char *name, int seed);
  void cone(float x, float z);
  void sawhorse(float x, float z, float yaw);
  void jersey(float x, float z, float yaw, float L, unsigned col, int tag);
  void kicker(float x, float z, float yaw, float L, float w, float h, float by = 0);  // plywood launch ramp on cinder blocks, rises along +x
  void quarter(float x, float z, float yaw, float L, float w, float h, float deck, const char *name,
               float by = CURB);  // x,z = centre of the transition; rises along +x
  void fence(vec3 a, vec3 b, float h);
  void busShelter(float x, float z, float yaw);
  static void cartWheel(MB &m, vec3 h, float q);  // pressed steel disc with holes and a red hub cap, on the outer face of a tyre; q is the side
  void hotdog(float x, float z, float yaw);
  void dumpster(float x, float z, float yaw, unsigned c, int tag);  // low two-yard container, both long rims can be ground
  void manhole(float x, float z, bool steam);
  void steamStack(float x, float z);
  void subway(float x0, float x1, float z0, float z1);  // stair opening runs along x, entered from the west end
  void boombox(vec3 p, float yaw);

  // ---- block-party dressing and kerb clutter ----
  static std::vector<vec3> sag(vec3 a, vec3 b, float drop, int n);
  void wire(const std::vector<vec3> &p, float r, unsigned c = 0x15161a);
  void stringLights(vec3 a, vec3 b, float drop);
  void pennants(vec3 a, vec3 b, float drop, int seed);
  // Vinyl banner hung between two cables, printed on both sides. a = lower left corner for a viewer facing it, r = width vector.
  void banner(vec3 a, vec3 r, float h, vec4 uv);
  void sneakers(vec3 p, unsigned c, int seed);
  void meter(float x, float z, float yaw);
  void garbage(float x, float z, int n, int seed, float r0 = .55f);  // black bags heaped at the kerb, plus a broken-down box
  void crate(MB &m, vec3 p, float yaw, unsigned c, int fill = 0);    // milk crate; fill 1 records, 2 fruit
  void bikeRack(float x, float z, float yaw, int bikes);
  // ---- fixtures of the wider city, built at the origin with y = 0 on the sidewalk ----
  void signPost();
  // Three metres of sidewalk shed. The wall is at x = 0, the road beyond x = 4.
  void shedBay();
  void newsstand();  // kiosk facing +x with a wall of magazines under a raised shutter
  void foodCart();   // coffee and doughnuts out of a steel box on wheels; the hatch is on -z
  void roundPlanter();
  void vent(vec3 p, float yaw);
  // Subway stairs at a corner: steps go down along +x between green railings, shut by a folding gate. p is the middle, at the kerb side. The street next to it
  // names the station.
  void station(vec3 p, float yaw);
  // DJ table, two decks and a mixer, speaker stacks at each end. Local +z faces the crowd.
  void djSet(float x, float z, float yaw);
  void popTent(float x, float z, float yaw);  // party canopy
  void roadSign(float x, float z, float yaw);
  void sidewalkSale(float x, float z, float yaw);  // folding table of bootleg CDs and sunglasses. Front = local +z
  void couch(float x, float z, float yaw);         // free to a good home; seat front edge grinds
  void aFrame(float x, float z, float yaw, vec4 uv);
  void fruitStand(float x, float z, float w);  // tiered produce boxes against the deli front (north side, faces +z)
  void gumball(float x, float z, unsigned c);
  void polePennant(float x, float z, float y, float side, int k);  // festival banner on a lamp post, facing up and down the street
  // Clothes line: shirts, trousers and a sheet pegged along a sagging cord.
  void laundry(vec3 a, vec3 b, int seed);
  // Flat artwork on the pavement.
  void groundArt(vec3 c, vec3 r, vec3 u, vec4 uv, float y = .006f) {
    sign({c.x - (r.x + u.x) * .5f, c.y + y, c.z - (r.z + u.z) * .5f}, r, u, uv, 0, {.92f, .92f, .92f});
  }

  // ---- vehicles that are scenery ----  Only box trucks are used, at a pier; the vehicles of the game are in vehicles/. Local +x is the nose; origin on the
  // ground.
  struct CarSpec {
    std::vector<vec2> top, wid;
    float y0, wf, wr, r, ra, belt, zb, roof, zr, a0, a1, c0, c1, bulge, crown;
  };  // top/wid: hood-roofline height and half width along x; a/c: windscreen and rear glass x at belt and roof
  static const CarSpec &carSpec(int kind);
  // pane receives see-through glass; without it (moving traffic) the windows are opaque mirrors. tint overrides the paint.
  void car(MB &m, int kind, MB *pane = nullptr, unsigned tint = 0);  // 0 cab, 1 sedan, 2 police, 3 van, 4 box truck
  struct CarShape;                                                   // the parts of car(), see kit_cars.cpp
  static void gapRear(MB &m, float x0, bool sd);
  void truckBody(MB &m);                                                  // cargo box, roll door, rails, step bumper and lamps
  void parked(float x, float z, float yaw, int kind, unsigned tint = 0);  // collision follows the hood, screens, roof and trunk
  // ---- buildings ----  facade frame: local x = along the wall, y = up, z = out toward the viewer
  struct BStyle {
    unsigned wall, trim;
    Mat mat;
    int floors;
    float bay;
    int kind;
    bool escape;
    bool tower;
  };  // kind 0 tenement, 1 cast iron, 2 limestone, 3 warehouse
  static const int WIN_N = 22;
  inline static std::vector<vec4> tShop, tNeon;
  inline static vec4 tGate, tGateZ, tWin[WIN_N];  // a shutter, clean and with zeph's scrawl at the foot
  static const std::vector<Shop> &shops();
  static int shopArt(int k) { return k == 21 ? 15 : k == 22 ? 21 : k; }
  void paintShops() { pack(&Kit::shops_); }
  void shops_(Sheet &A);
  // What each shop puts in its window: goods on a shelf, painted once and hung just inside the glass.
  void paintWindows(Sheet &A);
  struct ShopWindow;
  MB facade(vec3 o, vec3 r, vec3 n);

  void windowAt(MB &m, float x, float y, float w, float h, int kind, unsigned trim, int bay, float floorY, Rng &r,
                int hash);  // recess, sash, sill, lintel, glass
  static void acUnit(MB &m, float cx, float y, float zb);
  // Leaf cards scattered in an ellipsoid; flower = share of coloured ones.
  static void foliage(MB &m, vec3 c, vec3 h, int n, Rng &r, float size, float flower = 0);
  // Climbing vine on a wall: thins out toward the top and sides.
  static void vine(MB &m, float x, float y, float w, float h, int n, int seed);
  struct Op {
    float x, w;
    int t;
  };  // opening in a wall: 0 window, 1 bricked up, 2 boarded, 3 glass block
  // One storey of wall with openings cut into it, left to right.
  void band(MB &m, float xa, float xb, float y, float F, float sill, float wh, const std::vector<Op> &ops, unsigned trim, int kind, Rng &r, int hash);
  void gateTags(MB &m, float x, float y, float w, float h, float z, int k);
  static void downpipe(MB &m, float x, float y0, float y1);
  void fireEscape(MB &m, float x, float w, float base, int floors, float fh, int seed = 1);
  static void dish(MB &m, vec3 p, float r, float a);
  void waterTower(vec3 p, float s);
  // Sign on a bracket at right angles to the wall, readable from both directions.
  void bladeSign(MB &m, float x, float y, float w, float h, vec4 uv, unsigned edge);
  // Racks of goods: boards and front faces only. o = lower left as seen by a customer, u along the wall, n toward the customer.
  static void racks(MB &m, vec3 o, vec3 u, vec3 n, float L, float H, float iw, float step, const unsigned *pal, int np, Rng &r);
  // A shallow furnished shop behind the glass, between inner walls a and b.
  static void shopRoom(MB &m, float a, float b, int si, Rng &r, int open);
  void storefront(MB &m, float x0, float w, int k, float h, unsigned trim, Rng &r, bool gated,
                  int open = 0);  // open: 1 no wall to the left of the room, 2 none to its right, where another front turns the corner
  // Residential ground floor: a door up five stone steps between cheek walls that work as hubbas.
  void stoop(MB &m, vec3 o, float x0, float w, float h, const BStyle &b, Rng &r);
  // One mid-block building. o = bottom-left corner of the facade as seen from the street. A shop index of -1 is a stoop.
  // skip: side walls left open for a detailed party wall, 1 = local x 0, 2 = local x w.
  void building(vec3 o, vec3 r, vec3 n, float w, BStyle b, std::vector<int> shopIdx, int seed, float depth = 16, int skip = 0);
  // The long flank of a corner building: lot-line windows, some bricked up or boarded, pipes, parapet. rows[f] holds one letter per bay:
  // w window, b bricked, p plywood, g glass block, space = plain wall.
  void partyWall(MB &m, float w, unsigned col, const std::vector<const char *> &rows, int seed);
  // Back-of-house fittings for a blank ground floor. y0 = floor level in the facade frame.
  void steelDoor(MB &m, float x, float y0);
  void rollGate(MB &m, float x, float y0, float w, float h, vec4 uv, int tag = -1);
  // The stone at both ends of a shop front goes round the corner of the house. It stands LAP outside the end wall, where the two would show through each
  // other in one plane, and LAP behind the front, so that it vanishes in the pillar of a shop next door. y: height, z0 .. z1: depth of the pillar.
  void cornerStones(MB &m, float x0, float w, float y, float z0, float z1);
  void barWindow(MB &m, float x, float y, float w, float h, int k);
  void meters(MB &m, float x, float y);
  void billboard(vec3 c, float w, float h, float yaw, int ad, float leg = 2.f);  // rooftop billboard facing local +z; c is on the roof
  void scaffold(float x0, float x1, float z0, float z1);                         // sidewalk shed
  // ---- the layout ----
  void line(float x0, float z0, float x1, float z1, float w, unsigned c, float y = .004f);
  void put(int kind, float x, float z, float yaw = 0, float y = CURB) { prop(kind, {x, y, z}, yaw); }
  void ground_();
  void plaza();
  void park();
  // Plywood on pallets with angle-iron edges: a manual pad for the street.
  void streetPad(float x0, float x1, float z0, float z1);
  void puddles();
  void street();
  void city();
  // The two long party walls that frame the plaza and the park, facing west (x = 44) and east (x = -44).
  void flanks();
  static void floods(MB &m, float a, float b, float y, int n);
  // Ground floors behind the terrace and the park: service doors, gates, barred windows, pipes, paint.
  void backs();
  // ---- city blocks: streets, sidewalks, lots, buildings --------------------
  // blockNear makes everything seen and touched up close; blockFar draws the same plan from more than 150 m away with a few thousand vertices.
  // ---- printed matter for the wider city: shop fascias, marquees, street names, road markings ----
  // trade: d deli, p pizza, r restaurant, b bar, y cafe, g grocer, s souvenirs, v video, e electronics, f fabric and wholesale, c clothes, h shoes, x
  // drugstore, o office services, j jeweller, l laundry, n hair and nails, t tickets, q smart shop, m odds and ends
  struct Fascia {
    char trade;
    const char *name, *sub;
    unsigned bg, fg, trim;
    int font, look;
  };  // look: 0 framed board, 1 raised letters on dark, 2 split colour, 3 stripes, 4 roundel, 5 plain with a rule
  static const std::vector<Fascia> &fascias();
  struct Show {
    const char *house, *title, *line;
    unsigned bg, fg, hot;
    int font;
  };  // theatres and what is on. None of these ever ran
  static const std::vector<Show> &shows();
  struct Inn {
    const char *name;
    unsigned bg, fg;
    int font;
  };
  static const std::vector<Inn> &inns();
  static const char *face(int k);

  inline static std::vector<vec4> tFascia, tShow, tHouse, tInn, tInnUp, tAvName;
  inline static vec4 tStName[ST_HI + 1], tBwayName, tArrow[3], tBusLane, tRail, tGrate, tPark, tRates, tBank, tGarage, tBoards[6], tFireHouse, tFreight,
      tNoPark, tOneWayL, tNewsTop, tCoffee, tMags, tStation[ST_HI - ST_LO + 1], tShed, tHoist, tAutoBody, tMenuBoard, tNumber[6];
  void paintCity() { pack(&Kit::city_); }
  void city_(Sheet &A);
  // Its parts, in the order their pictures go onto the sheet.
  static void paintFascias(Sheet &A);
  static void paintStreetNames(Sheet &A);     // and the numbers over the office doors
  static void paintSidewalkSigns(Sheet &A);   // railings, gratings, kerb signs, the newsstand, subway stations
  static void paintPlacards(Sheet &A);        // builders, menu, freight door, fire house, body shop, bank
  static void paintMarquees(Sheet &A);        // and everything that is read from top to bottom
  static void paintArrowsAndRates(Sheet &A);  // paint on the road, hotel names, parking rates
  static void paintBoards(Sheet &A);
  // Shops that suit a trade list, dealt without repeats: the same order for a block every time, different next door.
  static int dealShop(const char *trades, int &hand, int salt);
  // ---- the street: kerbs, paint on the road, corner posts and everything that stands on the sidewalk ----
  bool farView = false;  // building the version seen from more than 150 m away
  // Flat polygon at height y with an optional kerb wall down to the road.
  void padPoly(const Poly &p, float y, Finish top, Finish side, float drop);

  // The outline of a pad with its corners named, wound so that walking along it keeps the block on the left hand and the road on the right (normal n points at
  // the road).
  struct Side {
    vec2 a, b, d, n;
    float L, walk;
    int av, st;
    bool bway;
  };  // av or st: which avenue or street it faces, -1 if none
  static Poly wound(Poly p);
  static Poly tidy(const Poly &p);
  static std::vector<Side> sides(const Poly &pad);
  static float walkDepth(vec2 n) { return fabsf(n.x) > .995f ? WALK_AV : fabsf(n.y) > .995f ? WALK_ST : BWAY_WALK; }

  // ---- corner posts and signals ----
  // Every signalled junction gets a mast arm on the far right corner for its avenue and street traffic, and one on the opposite corner when either road is
  // two-way. Otherwise two short poles repeat the signal.
  struct SignalHead {
    vec3 p, n;
    int phase;
    bool walk;
    vec3 post;
  };  // p: middle of the housing (red .3 above it, green .3 below), n: the way it faces, phase: whose light it shows, walk: a WALK sign, for people going the
      // same way as that phase, post: foot of its pole
  struct Corner {
    int node;
    vec2 v, e0, e1;
    vec3 p;
    int sx, sz, kind;
    float yaw;
  };  // v: kerb corner, e0 e1: the ways along its two kerbs. kind: 0 plain, 1 mast arm, 2 mast arm mirrored, 3 short pole, 4 lamp with street names
  static std::vector<Corner> corners(const Block &b);
  // Lamp housings on the corner posts of a junction. The traffic system lights them.
  static void signalHeads(int node, std::vector<SignalHead> &out);
  static void housing(MB &m, vec3 c, float yaw, bool walk);  // yellow three-lamp signal, or a WALK box, facing yaw
  void mastArm(bool mirror);                                 // pole with an arm over the avenue along +x; the heads look toward +z, or -z when mirrored
  void shortSignal();
  // Heavy cast lamp standard at a corner with the street names on it. Not a prop: its signs are its own, and it stops a car.
  void cornerLamp(const Corner &c);
  static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }

  // ---- what stands where along the kerbs. Pure data, so the traffic system can ask for the legal parking spaces of any block ----
  struct Spot {
    vec3 p;
    float yaw;
    int want;
  };  // a parking space: centre of the car on the road, heading. want: 0 anything, 1 a cab stand, 2 trucks loading, 3 a parking lot stall
  struct Item {
    int kind;
    vec3 p;
    float yaw;
  };
  struct Cut {
    float s0, s1;
  };  // stretch of kerb lowered for a crossing or a driveway
  static bool stationAt(int av, int n);
  // ---- the plan: which building stands on which lot. Pure data from the block number, shared by the near and far versions ----
  enum Use {
    US_TENEMENT,
    US_BROWNSTONE,
    US_LOFT,
    US_PREWAR,
    US_POSTWAR,
    US_HOTEL,
    US_OFFICE,
    US_SLAB,
    US_THEATRE,
    US_GARAGE,
    US_BANK,
    US_RETAIL,
    US_SITE,
    US_PARKING,
    US_POCKET,
    US_SHED,
    US_FIRE
  };
  enum Face { FC_PARTY, FC_REAR, FC_STREET, FC_AVENUE };  // a wall against a neighbour, over the back yards, on a side street, on an avenue or Broadway
  struct Tier {
    Poly p;
    std::vector<uint8_t> face;
    float y0, y1;
  };  // one stack of floors; heights above the sidewalk
  struct Lot {
    Poly p;
    std::vector<uint8_t> face;
    int use, floors, seed, style;
    float G, F, H;
    unsigned wall, trim;
    Mat mat;
    std::vector<Tier> tier;
    bool corner, main;
  };  // G: height of the ground floor, F: of the others, H: roof. style: M_FACADE style or M_CURTAIN tint. main: the avenue is its front

  static float centre(float x, float z);  // 1 in the middle of the business district, 0 by the rivers
  static int useOf(char c);               // plan letters in the order of Use
  // The mix along an avenue (a) or in the middle of a block (i).
  static const char *avenueMix(int a, int n);
  static const char *middleMix(int i, int n);
  static std::vector<uint8_t> faces(const Poly &q, const std::vector<Side> &yard);  // which kind of wall each edge is, by the building line it lies on
  static Lot makeLot(const Poly &raw, int use, const std::vector<Side> &yard, Rng &r);
  static float usual(int use);  // usual width of a lot on the street
  static std::vector<Lot> plan(const Block &b);
  static void expose(std::vector<Lot> &out);  // walls that no neighbour covers look over a yard and get windows
  static bool inside(const Poly &p, vec2 q);  // for outlines wound the way lots are

  // ---- the ground floor, cut into modules along each street front ----
  enum ModKind { MD_WALL, MD_SHOP, MD_OLD, MD_DOOR, MD_STOOP, MD_LOBBY, MD_APT, MD_HOTEL, MD_DOCK, MD_THEATRE, MD_GARAGE, MD_BANK, MD_GATE, MD_FIRE };
  struct Module {
    int kind;
    float x, w;
    int art;
  };  // art: which sign, show, hotel...
  static bool drives(int k) { return k == MD_GARAGE || k == MD_GATE || k == MD_FIRE; }  // needs a lowered kerb
  static const char *tradesAt(vec2 c, bool ave);                                        // what is sold around here
  static std::vector<Module> modules(const Lot &l, size_t e, int salt);
  // ---- building it: walls, ground floors, roofs. farView keeps the outline, colours and signs and drops the rest ----
  static vec3 alongOf(const MB &m) { return {m.X.m[0], 0, m.X.m[2]}; }
  void hold(const MB &m, vec3 lo, vec3 hi, int surf, bool thin = true);  // a solid box given in wall space
  void edgeRail(const MB &m, vec3 a, vec3 b, int surf, const char *name) {
    if (!farView) rail({xform(m.X, a), xform(m.X, b)}, surf, name);
  }
  static void flatWall(MB &m, float x0, float x1, float y0, float y1, float z = 0) {
    if (x1 - x0 > .01f && y1 - y0 > .01f) m.quad({x0, y0, z}, {x1, y0, z}, {x1, y1, z}, {x0, y1, z});
  }
  static Finish wallOf(const Lot &l, float shade = 1) {
    return S(rgb(l.wall) * shade, l.mat == M_CURTAIN || (l.style >= 1 && l.style <= 5) ? M_STONE : M_BRICK, .9f, 0, .5f);
  }
  // The upper floors: one quad whose shader draws the windows, scaled so that a whole number of bays fits.
  static void windows(MB &m, const Lot &l, float W, float x0, float x1, float y0, float y1, float z = 0);

  // ---- ground floor modules, each x0..x0+w wide and G high ----
  void shopLite(MB &m, float x0, float w, float G, int k, unsigned trim, int seed);
  // Plain street level: stone or brick with a few barred windows.
  void groundWall(MB &m, float x0, float w, const Lot &l, int seed);
  void tenementDoor(MB &m, float x0, float w, const Lot &l, int seed);
  // Glass lobby with a lit marble hall behind it. art: street number over the door, or -1 for a bay without one.
  void lobby(MB &m, float x0, float w, const Lot &l, int art);
  // Apartment house door with its canopy out to the kerb.
  void canopyDoor(MB &m, float x0, float w, const Lot &l, int seed, float walk);
  void flagpole(MB &m, float x, float y, int k);
  void hotelDoor(MB &m, float x0, float w, const Lot &l, int k);
  // Loading platform on the sidewalk: a chest-high ledge with a steel lip.
  void dock(MB &m, float x0, float w, const Lot &l, int seed);
  void gates(MB &m, float x0, float w, const Lot &l, int seed, bool sign);
  bool bayOpen = false;  // the garage being drawn can be driven into; the others have their shutter down
  static constexpr float BAY_D = 9, BAY_H = 4.4f, BAY_UP = 2.0f;
  void garageDoor(MB &m, float x0, float w, const Lot &l);
  void theatre(MB &m, float x0, float w, const Lot &l, int k);
  void bank(MB &m, float x0, float w, const Lot &l);
  void fireHouse(MB &m, float x0, float w, const Lot &l);

  void module(MB &m, const Lot &l, const Module &q, int seed, float walk);
  // ---- upper floors, roofs and lots without a building ----
  // Fire escape with cut-out railings and gratings: cheap enough for every tenement.
  void escapeLite(MB &m, float x, float w, float base, int floors, float F, int seed);
  void waterTankFar(vec3 p, float s);
  // Tar, parapet and what stands on it. top: the last tier, which carries the machinery.
  void roof(const Lot &l, const Tier &t, bool top);
  // The one garage door of a building that leads somewhere: the edge it is in and its x range there. -1: none, or the plot is too shallow.
  static int garageBay(const Lot &q, int salt, float &a, float &b);
  // The solids of a building with a drive-in bay: everything but the bay, and the ramp in it.
  void carveBay(const Poly &p, int e, float a, float b, float top);
  void raise(const Lot &l, int salt);                      // one building
  void hoarding(vec2 a, vec2 b, float y, float w, int k);  // rooftop billboard over the front of a building

  // ---- open ground: plazas, parking lots, building sites ----
  void granite(vec3 lo, vec3 hi, unsigned c, const char *name) {
    ledge(lo, hi, S(c, M_STONE, .35f, 0, 1), SF_CONCRETE, name, S(rgb(c) * 1.12f, M_STONE, .25f, 0, 1), false);
  }
  void plazaFurniture(const Lot &l, const Tier &t);  // ledges and planters on the open strip in front of a slab
  // Pocket park between two buildings: steps up to a terrace with a rail, planters and a water wall. Built for sitting; skated after dark.
  void pocket(const Lot &l);
  void parkingLot(const Lot &l, int salt);
  static std::vector<Spot> stalls(const Lot &l);  // two rows of cars nose to the side walls
  static Finish yelRail() { return S(0xe0a818, M_METAL, .5f); }
  // Steel frame going up behind a plywood fence, with a tower crane.
  void site(const Lot &l);
  // ---- the layout of every sidewalk: driveways, stops, posts, trees, parking ----
  enum { IT_SUBWAY = PR_COUNT, IT_VENT, IT_STEAM };
  struct Street {
    std::vector<Item> item;
    std::vector<Spot> spot;
    std::vector<std::vector<Cut>> cut;
  };  // cut: one list per side, pads in order
  static float yawTo(vec2 f) { return atan2f(f.y, f.x); }                                 // yaw whose +x looks along f
  static float faceTo(vec2 f) { return atan2f(f.x, -f.y); }                               // yaw whose -z looks along f: benches and shelters
  static bool ramp57(const Side &s, float x) { return s.st == 57 && x < avX(A10) + 12; }  // the bridge approach runs over this stretch
  static Street furnish(const Block &b, const std::vector<Lot> &lots);
  static int newsKind(int k) { return k & 3 ? PR_NEWS2 + (k & 3) - 1 : PR_NEWSBOX; }
  // Legal parking spaces of a block, clear of hydrants, crossings, bus stops and driveways. Position is the middle of the car at road level.
  static void kerbSpots(const Block &b, std::vector<Spot> &out);  // nobody parks at the foot of the post office steps: somebody might come down them

  // ---- pavement ----
  // Sidewalk slab with rounded corners, a granite kerb and lowered stretches. The solids follow: ramps really are ramps.
  void pavement(const Poly &pad, const std::vector<std::vector<Cut>> &cuts, size_t first, bool solidToo);
  void walks(const Block &b, bool solidToo);

  // ---- the roadway: asphalt and everything painted on it ----
  void roads(float x0, float x1, float z0, float z1);
  void median(vec3 c, float hl, float w);  // Park Avenue's planted strip
  // ---- the block party's own block: what surrounds the old street, and how it looks from far away ----
  // The buildings of kit_oldblock.cpp as lots, so that the far version has the same outlines and colours.
  static std::vector<Lot> skateOld(int n);
  // The rest of the two blocks: a row on 48th Street, thin fronts on 46th against the backs of the plaza's buildings, and the avenue corners.
  static std::vector<Lot> skateLots(int n);
  static std::vector<Spot> skateCars();  // both kerbs of the closed street
  // Shops and windows for the walls of the old corner buildings that now stand on an avenue.
  void dress(vec3 o, vec3 r, float w, float H, unsigned wall, unsigned trim, int style, int seed);
  void skateEdges(int n);
  // Keeps the part of everything built so far that lies on this tile's side of 47th Street, without the old blind walls on the avenues.
  void keepHalf(bool north);
  void skateNear(const Block &b);
  void skateFar(const Block &b);
  void protoProp(int k);  // prototypes stand on y = 0 and face +x
  void farTree(vec3 p, unsigned leaf);
  // Posts, props and people magnets along the kerbs of a block; from afar only the trees.
  void sidewalkLife(const Block &b, const std::vector<Lot> &lots);
  void posts(const Block &b);
  void openGround(const Lot &l, int salt);
  void cityBlock(const Block &b);
  // Courtyards between the rows: board fences, a tree, laundry lines.
  void yards(const Block &b, const std::vector<Lot> &lots);
  void blockNear(const Block &b);
  void blockFar(const Block &b);

  // ---- where the map ends: one more row of blocks beyond 33rd and 60th Street, then the skyline ----
  static Block beyond(bool north, int i);
  // Between the last avenue and the water at both ends of the map: a strip of park with a path and a railing on the quay.
  void riverEnd(bool west, float x0, float x1, float z0, float z1);
  void edge(bool north, int i, float x0, float x1, float z0, float z1);
  void edgeNear(bool north, int i, float x0, float x1, float z0, float z1) { edge(north, i, x0, x1, z0, z1); }
  void edgeFar(bool north, int i, float x0, float x1, float z0, float z1);
  // ---- the west side ----
  // Times Square and its theatres, Herald Square, the arena, the post office, the bus terminal, the Empire State, Bryant Park and the library, the
  // convention center. Every builder makes the near and the far version from the same numbers, so the swap between them cannot be seen; `nr` adds solids,
  // ledges, props and relief.
  struct WWall {
    vec3 o, r, n;
    float w;
  };  // a straight wall seen from outside: lower left corner at the pavement, direction along it, outward normal, length
  static Poly wRect(float x0, float x1, float z0, float z1) { return {{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}}; }
  static Poly wCut(const Poly &p, float x0, float x1, float z0, float z1) {
    return clipPoly(clipPoly(clipPoly(clipPoly(p, {x0, 0}, {1, 0}), {x1, 0}, {-1, 0}), {0, z0}, {0, 1}), {0, z1}, {0, -1});
  }
  static Poly wIn(const Poly &p, float d) {
    return insetPoly(p, [d](vec2) { return d; });
  }
  static Poly wLine(const Poly &pad) {
    return insetPoly(pad, [](vec2 n) { return fabsf(n.x) > .995f ? WALK_AV : fabsf(n.y) > .995f ? WALK_ST : BWAY_WALK; });
  }  // building line behind the sidewalks
  static bool wHas(const Poly &p, vec2 q);
  static WWall wSide(vec2 a, vec2 b, float y = CURB);  // from left foot to right foot
  static std::vector<WWall> wWalls(const Poly &p, float y = CURB);
  static WWall wFace(const Poly &p, vec2 n);  // the wall that looks most in direction n
  MB wAt(const WWall &w) { return facade(w.o, w.r, w.n); }
  static vec3 wPt(const WWall &w, float x, float y, float z) { return w.o + w.r * x + vec3{0, y, 0} + w.n * z; }
  static Finish wStyle(int st, unsigned c) {
    return st < 10 ? S(c, M_FACADE, .9f, 0, st / 8.f) : S(c, M_CURTAIN, .1f, 0, (st - 10) / 8.f);
  }  // 0..7 a masonry wall with windows, 10.. a glass curtain wall
  // One wall of windows as a single quad, its bays fitted to the width.
  void wSkin(const WWall &w, float y0, float y1, Finish f, int seed, float x0 = 0, float x1 = -1);
  void wPiers(const WWall &w, float y0, float y1, float bay, float half, float d, Finish f, float x0 = 0, float x1 = -1);
  void wBelt(const WWall &w, float y, float h, float d, Finish f);
  enum { WM_NOSOLID = 1, WM_PLAINTOP = 2, WM_PIERS = 4, WM_CORNICE = 8 };
  // A block of building over a convex outline, y measured from the pavement. On the side that faces "shops" the wall starts above them: they have rooms of
  // their own.
  void wMass(const Poly &p, float y0, float y1, Finish f, int seed, bool nr, int k = 0, unsigned trim = 0xb0a894, vec3 shops = {0, 0, 0});
  // Rooftop plant: a bulkhead both versions show, and the small stuff up close.
  void wRoof(const Poly &p, float y, int seed, bool nr, bool tank = false);

  // ---- signs ----
  static Finish wVideo(int ch, float em = .30f) { return S(0xffffff, M_SCREEN, .5f, em, (ch & 15) / 16.f); }
  void wBoard(const WWall &w, float x, float y, float W, float H, vec4 uv, float em, bool nr, float out = .6f,
              int video = -1);  // a framed board standing off the wall; video >= 0 shows that channel instead of a picture
  // Fills part of a wall with a patchwork of video and printed boards. Stepping through the pictures keeps neighbours different.
  void wSigns(const WWall &w, float x0, float x1, float y0, float y1, int seed, bool nr, float maxW = 15);
  // Letters on a dark raceway, for names over doors and along roofs.
  void wName(const WWall &w, float cx, float y, float h, vec4 uv, float em, float z = .12f);
  void wBlade(const WWall &w, float x, float y, float h, float d, vec4 uv, bool nr,
              unsigned edge = 0x8a1a1a);  // sign standing out over the sidewalk, read from both sides
  // A row of bulbs as small quads facing out of the wall frame.
  static void wBulbs(MB &m, vec3 a, vec3 b, vec3 up, float step, float s = .07f);
  // Theatre canopy with the title on three sides, doors and poster cases under it.
  void wMarquee(const WWall &w, float cx, float W, int show, bool nr, float D = 4.1f);
  // Ground floor of glass with shops behind it; kinds pick the room and the name above.
  void wGlass(const WWall &w, float x0, float x1, int kind, bool nr, float h = 4.3f, unsigned trim = 0x2c3034, bool posh = false);
  // Detailed storefronts from the skate block's builder, about ten metres each.
  void wShops(const WWall &w, float x0, float x1, int seed, bool nr, int open = 0);
  void wLamp(vec3 p, vec3 c, float r) { lights.push_back({p, c, r, {0, 0, 0}, 0}); }

  // ---- masonry ----
  // Round-headed window or doorway laid on a wall: glass, raised surround with a keystone, bars.
  static void wArch(MB &m, float cx, float y, float w, float h, Finish glass, Finish trim, float d, float uSeed = 0, int bars = 2);
  static void wColumn(MB &m, vec3 p, float r, float h, Finish f, int seg = 14);  // base mouldings, tapered shaft, leafy capital, abacus
  void wBalustrade(vec3 a, vec3 b, Finish f, float h = .95f, bool rl = true,
                   const char *nm = "Stone Balustrade");                           // piers, turned balusters and a broad rail that can be ground
  static void wFigure(MB &m, vec3 p, float yaw, float h, Finish f, int pose = 0);  // draped stone or bronze figure, front along +x
  // A flight of steps up the local +x axis from p (foot, middle): n risers over half width hw. Solid all the way down.
  void wSteps(vec3 p, float yaw, int n, float rise, float tread, float hw, Finish f, bool nose = true);
  // Sloped cheek block beside a flight, ground as a hubba; from the foot a (top height ya) to the head b (yb).
  void wHubba(vec3 a, vec3 b, float hw, float lift, Finish f, const char *nm = "Hubba Ledge");
  // A drivable slope of concrete or timber from a to b (middle of the low and the high end), with its underside closed.
  void wSlope(vec3 a, vec3 b, float hw, Finish top, Finish side, int surf, bool nr, float thick = -1);
  void wBeam(MB &m, vec3 a, vec3 b, float w, float h);
  void wFlag(vec3 p, float h, int seed);

  // ---- streets around our blocks ----
  // Lamps and clutter along the kerbs (posts() sets the signals). trees: every other lamp gap gets one.
  void wKerb(const Block &b, bool trees = false);
  void wStreet(const Block &b, bool nr, bool trees = false);

  // ---- printed art of the west side: billboards, theatre boards, names in stone and neon. Every brand and show is made up ----
  inline static vec4 twWide[16], twTall[12], twShow[16], twBlade[8], twTick[2], twName[10], twCarve[3], twWin[4], twDoor[2], twWork[4], twGate, twClock, twYear,
      twBus[3], twBag, twPort, twCup, twFlag, twPosh[8];
  static void wGrad(Paint &p, unsigned lo, unsigned hi, float x, float y, float w, float h, int n = 48) {
    for (int i = 0; i < n; i++) p.fill(hex(mix3(lo, hi, (i + .5f) / n)), x, y + h * i / n, w, h / n + 1);
  }
  static void wCity(Paint &p, unsigned c, unsigned lit, float y, float h, int seed);
  static void wBottle(Paint &p, float x, float y, float s, unsigned c, unsigned lab);
  static void wShoe(Paint &p, float x, float y, float s, unsigned a, unsigned b);
  static void wFace(Paint &p, float x, float y, float s, unsigned skin, unsigned hair, unsigned lip);
  void paintWest();
  // Its parts, in the order their pictures go onto the sheet.
  static void paintWestPosters();     // the upright ones
  static void paintWestBlades();      // hotel and theatre signs read from top to bottom
  static void paintWestBillboards();  // twelve of the sixteen wide ones
  static void paintWestShows();       // boards over the theatre doors, running news
  static void paintWestNames();       // carved into stone and over the big entrances
  static void paintWestDisplays();    // dressed shop windows, theatre doors
  static void paintWestNotices();     // garage and bus terminal
  static void paintWestFittings();    // the year on the tower, clock, roller gate, the big store's bag and flag
  static void paintWestSmallAds();    // the last four wide ones, convention hall, noodle cup, names of the smart shops
  // ---- Times Square: ten blocks around the crossing of Broadway and 7th Avenue ----
  enum WLotKind { WL_SIGN, WL_OLD, WL_OFFICE, WL_THEATER_N, WL_THEATER_S, WL_HOTEL, WL_CLOCK, WL_FINS, WL_CORNER };
  struct WLot {
    float x0, x1, f0, f1, ph, h, in;
    int st;
    unsigned col;
    int k;
  };  // f0..f1: share of the block's depth, north to south; ph: podium height, in: how far the tower stands back from it; st: see wStyle
  static const std::vector<WLot> &timesLots(int i, int n);
  void theatre(const Poly &p, float side, float H, int show, int seed, bool stone, bool nr);
  // A mid-block or avenue building without signs: windows, cornice, shops on the avenue side and a plain base with doors on the street.
  void oldBlock(const Poly &p, const WLot &l, int seed, float ave, bool nr);
  // Granite ledges, planters and a bar on the paving in front of a slab.
  void wPlaza(float x0, float x1, float z0, float z1, int seed);
  void timesLot(const Block &b, const Poly &in, const WLot &l, int seed, float ave, float sq, bool nr);
  // The narrow tower between 7th Avenue and Broadway, its outline on the ground.
  static Poly tickerPoly();
  void tickerTower(bool nr);
  void timesIsland(const Poly &pad, int n, bool nr);
  void timesBlock(const Block &b, bool nr);
  // What moves or changes with the hour, drawn each frame on the main thread: the headline bands, and the floodlit top of the Empire State after dark.
  static void westLive(MB &b, vec3 eye);
  // ---- 34th Street: the store on Herald Square, the arena, the post office, the Empire State; and the bus terminal ----
  static constexpr float WE_X = 718, WE_Z = 1027.5f;  // axis of the Empire State
  // Stages of the tower: half width east-west, half depth, foot and head above the pavement.
  struct WStage {
    float hx, hz, y0, y1;
  };
  static const std::vector<WStage> &empireStages();
  // From the 72nd floor up, about the axis. glow: the shell of floodlight that is laid over it after dark, a little larger so it hides the stone.
  static void wCrown(MB &m, bool glow);
  inline static GpuMesh wGlowMesh;
  void empire(const Block &b, bool nr);

  // ---- the department store that fills a whole block, and the little square in front of it ----
  void herald(const Block &b, bool nr);

  // ---- the round arena behind its office slab ----
  void wOvalSolid(float x, float z, float a, float b, float y0, float y1);
  void arena(const Block &b, bool nr);

  // ---- the post office: twenty columns' worth of granite over a full-width flight of steps, and a truck run straight through the mail hall ----
  void postOffice(const Block &b, bool nr);

  // ---- the bus terminal: two wings joined over 41st Street, steel X-trusses, a ramp up to rooftop parking and a gap to jump between the roofs ----
  void wTruss(const WWall &w, float x0, float x1, float y0, float y1, float bay, bool nr, float out = .9f);
  void wCoach(vec3 p, float yaw, unsigned stripe);  // a motor coach laid up for the night, nose along +x
  void busTerminal(const Block &b, bool nr);
  // ---- the park behind the library: one double block from 42nd to 40th. Tile 41 owns the library and the north half of the park, tile 40 the south half ----
  void wLion(vec3 p, float yaw, Finish f);                      // couchant, head up, paws out in front
  static void wChair(MB &m, vec3 p, float yaw);                 // folding green bistro chair
  void wTable(float x, float z, float y, int seed, bool open);  // round table, three or four chairs, sometimes an umbrella
  void wKiosk(float x, float z, float y, int k);                // little pavilion with a copper roof
  void wCarousel(float x, float z, float y);
  void library(bool nr);
  void bryant(const Block &b0, bool nr);

  // ---- the glass hall along the river: one building over four blocks, with 35th, 36th and 37th Street running underneath it ----
  static constexpr float CV_X0 = -418, CV_X1 = -278, CV_Z0 = 696, CV_Z1 = 941;
  void wLattice(const WWall &w, float y0, float y1, float cell, bool nr);  // the space frame behind the glass, drawn as light tubes on it
  void convention(const Block &b, bool nr);
  bool westNear(const Block &b) { return west(b, true); }
  bool westFar(const Block &b) { return west(b, false); }
  // Returns true when a block is one of ours, false to leave it to the ordinary city builder. block() of the east side does the same.
  bool west(const Block &b, bool nr);
  // ---- the East Side landmarks and Central Park ----------------------------
  // Every landmark is one function that draws both versions. `nr` (near) adds relief, street-level detail, props and solids; outline, heights and colours are
  // shared, so the swap is hard to see.
  struct East {
    Kit &k;
    const bool nr;
    MB m;
    East(Kit &kit, bool near_) : k(kit), nr(near_), m(&kit.mesh) {}
    inline static vec4 tHall, tMarq, tBill, tRelief, tClock, tTerm, tTrans, tRose, tDoor, tLancet, tMuseum, tBan[3], tDeco, tFrieze, tCiti, tHotel, tConcert,
        tPost[3], tZoo, tRink, tBoat, tMosaic, tFlags[12], tClosed, tEntry, tLobby, tSussex, tMerid, tLyra, tLow, tMarket, tAwn, tVaria, tStudio, tTile,
        tPlaque;
    const float C = CURB;
    std::vector<vec4> keep;  // keep: x0 x1 z0 z1 of places where street() must not plant lamps or trees

    // ---- finishes ----
    static Finish lime(float k = 1) { return S(rgb(0xc6bba2) * k, M_STONE, .8f, 0, .8f); }
    static Finish granite(unsigned c = 0x8d8a86) { return S(c, M_STONE, .55f, 0, .9f); }
    static Finish gold() { return S(0xe6b04a, M_METAL, .30f, .02f, .85f); }
    static Finish bronze() { return S(0x5a4630, M_METAL, .42f, 0, .6f); }
    static Finish steel() { return S(0xd4d8de, M_METAL, .22f, 0, .95f); }
    static Finish iron() { return S(0x23282a, M_METAL, .5f, 0, .25f); }
    static Finish verdigris(float k = 1) { return S(rgb(0x6fa08c) * k, M_ROOF, .8f); }
    static Finish roofing() { return S(0x5e5850, M_ROOF, .95f); }
    static Finish dark() { return S(0x14171a, M_PLAIN, .35f); }
    static Finish lit(unsigned c, float e = .4f) { return S(c, M_GLOW, .5f, e); }
    static Finish face(unsigned c, int style) {
      return S(c, M_FACADE, .85f, 0, style / 8.f);
    }  // see M_FACADE: 0 tenement 1 pre-war 2 post-war 3 ribbed 4 concrete grid 5 glass and panel 6 loft 7 dark brick
    static Finish curtain(unsigned c, int tint) { return S(c, M_CURTAIN, .12f, 0, tint / 8.f); }  // 0 blue-green 1 bronze 2 silver 3 black 4 green 5 clear blue

    // ---- outlines, wound so that walking along an edge keeps the outside on the right hand of someone facing the wall ----
    static Poly rc(float x0, float x1, float z0, float z1) { return {{x0, z1}, {x1, z1}, {x1, z0}, {x0, z0}}; }
    static Poly cham(float x0, float x1, float z0, float z1, float c) {
      return {{x0 + c, z1}, {x1 - c, z1}, {x1, z1 - c}, {x1, z0 + c}, {x1 - c, z0}, {x0 + c, z0}, {x0, z0 + c}, {x0, z1 - c}};
    }
    static Poly ngon(float x, float z, float r, int n, float ph = 0);
    MB fr(vec2 a, vec2 b, float y);  // wall space along a..b: x along, y up, z out

    // ---- massing ----
    void solidP(const Poly &p, float y0, float y1, int surf = SF_CONCRETE);
    void box(vec3 lo, vec3 hi, Finish f, int surf = -1, bool thin = false, int skip = 0);
    // One wall. Window materials get whole bays and storeys: v0 is the height above the pavement their grid starts from.
    void wall(vec2 a, vec2 b, float y0, float y1, Finish f, int seed = 0, float v0 = -1);
    void walls(const Poly &p, float y0, float y1, Finish f, int seed = 0, float v0 = -1) {
      for (size_t i = 0; i < p.size(); i++) wall(p[i], p[(i + 1) % p.size()], y0, y1, f, seed + (int)i, v0);
    }
    void lid(const Poly &p, float y, Finish f) { k.padPoly(p, y, f, Finish(), 0); }
    void prism(const Poly &p, float y0, float y1, Finish f, int seed = 0, float v0 = -1, bool solid = true);
    // A string course or cornice of height h standing d off the wall.
    void course(const Poly &p, float y, float h, float d, Finish f);
    void cornice(const Poly &p, float y, float h, float d, Finish f, bool dentils = true);
    void parapet(const Poly &p, float y, float h, Finish f, float t = .35f);
    // Vertical piers standing off a wall, one per `step`, so that a tall flat wall catches the light.
    void ribs(vec2 a, vec2 b, float y0, float y1, float step, float w, float d, Finish f, bool ends = true);
    void ribs(const Poly &p, float y0, float y1, float step, float w, float d, Finish f) {
      for (size_t i = 0; i < p.size(); i++) ribs(p[i], p[(i + 1) % p.size()], y0, y1, step, w, d, f);
    }
    // A stepped tower: each tier stands on the one below. Near ones get piers, belt courses and parapets.
    struct Tier {
      Poly p;
      float y1;
    };
    void tower(const std::vector<Tier> &t, float y0, Finish f, Finish trim, int seed, float ribStep = 0, float ribW = .7f, float ribD = .35f, float v0 = -1);
    // Rooftop clutter: lift housings, cooling towers, ducts.
    void plant(float x0, float x1, float z0, float z1, float y, int seed);

    // ---- arches ----
    static vec2 arcAt(float s, float hw, float rise,
                      bool pointed);  // the curve of an arch from its left springing (s = 0) to the right one, seen from the middle of the springing line
    struct Arch {
      float cx, hw, sill, spring, rise;
      bool pointed = false;
    };
    // Wall panel with an arched hole in it and the reveal going t deep.
    void arched(MB &w, float x0, float x1, float y0, float y1, Arch a, float t, Finish f, Finish in);
    // The pane in an arch at depth z. uv spans the opening when given, else metres.
    void pane(MB &w, Arch a, float z, Finish f, const vec4 *uv = nullptr, float u0 = 0);
    // Moulding of width b and depth d round an arch and down its jambs.
    void archTrim(MB &w, Arch a, float b, float d, Finish f, bool jambs = true);

    // ---- classical parts ----
    void column(vec3 p, float h, float r, Finish f, bool fluted = false);
    void balustrade(vec3 a, vec3 b, float h, Finish f, bool solid = true, const char *name = nullptr);
    // Flight of steps climbing along `yaw` from its foot. hub: hubba ledges down both sides, rl: handrails between them.
    void stairs(vec3 foot, float yaw, float w, int n, float rise, float run, Finish f, int hub = 0, int rl = 0);
    // Sloped ledge down the side of a flight: from height y0 at the foot to y1 at the top.
    void hubba(vec3 foot, float yaw, float L, float y0, float y1, float hw, Finish f);
    // Ramp or sloped pavement rising along yaw.
    void slope(vec3 foot, float yaw, float L, float w, float h, Finish f, int surf = SF_CONCRETE, bool sides = true);
    void ledge(vec3 lo, vec3 hi, const char *name, unsigned c = 0x6a6560);
    // Stone trough of clipped hedge or autumn flowers whose rim can be ground.
    void bed(vec3 lo, vec3 hi, const char *name, int seed, float flower = .35f, float hedge = .35f, unsigned c = 0xa89f8e);
    // ---- street level of a tower ----
    // Glass front with metal frame, doors and a canopy: height h along a..b.
    void lobby(vec2 a, vec2 b, float y, float h, Finish frame, int seed = 0, bool canopy = true);
    // A row of shops along a..b with party piers between them; far away just dark glass under a coloured band.
    void shopRow(vec2 a, vec2 b, float y, float h, unsigned trim, int seed, int open = 0);  // open: 1 another row turns the corner at a, 2 at b

    // ---- sculpture ----
    // A stone or metal person: joints in metres for a 1.8 m figure. up-raised arms, a seat or a stride are all just joints.
    struct Pose {
      vec3 hip, chest, head, lh, le, rh, re, lk, lf, rk, rf;
    };  // hips, chest, head; left and right hand, elbow, knee, foot (left is -z)
    void figure(vec3 at, float yaw, float s, Finish f, const Pose &o, bool robe = false);
    static Pose standing();
    static Pose seated();
    // Horse at a walk, forward +x.
    void horse(vec3 at, float yaw, float s, Finish f);
    void flag(vec3 p, float h, vec4 uv, float yaw, float w = 1.9f);  // pole with a cloth caught in the wind
    // Four-sided street clock, lantern post, bollards.
    void lantern(vec3 p, float h = 3.7f);  // park lamp post: fluted iron with a glass bell
    // Basin of water with a rim that grinds. Water is solid: it is ankle deep.
    void pool(vec3 lo, vec3 hi, const char *name, unsigned c = 0x6a6560, float rim = .45f);
    void jet(vec3 p) {
      if (nr) k.emit.push_back({4, p});
    }  // fountain plume
    void cyl(vec3 a, float h, float r0, float r1, int seg, Finish f, int surf = -1, bool caps = true);
    // Hipped roof over a rectangle, with an optional flat deck of half size (fx, fz) on top.
    void hip(float x0, float x1, float z0, float z1, float y0, float y1, float in, Finish f, float inz = -1);
    void cone(const Poly &p, float y0, vec3 top, Finish f);

    // ---- ground ----
    // Roadway halves, sidewalks and kerb furniture of one of our blocks. The city builder's own street helpers do the paving, so the two always match.
    void street(const Block &b, bool trees = true);
    void paving(float x0, float x1, float z0, float z1, float y, Finish f);
    void wheelRamp(vec3 p, float yaw, float L, float w, float h);
    // An ordinary mid-block building: shops at the pavement, window walls above, cornice or parapet, roof clutter. shopSides: bit 0 south, 1 east, 2 north, 3
    // west.
    void plain(float x0, float x1, float z0, float z1, float h, unsigned col, int style, unsigned trim, int seed, int shopSides, float setAt = 0,
               float setBy = 0);

    // ---- printed art: signs, reliefs, clocks, stained glass, flags. Two atlas pages ----
    static void paint();
    // Its parts, in the order their pictures go onto the sheet.
    static void paintUprights();  // music hall sign, museum banners, tower and church doors
    static void paintPictures();  // relief, clock, stained glass, mosaic, the ice of the rink, bronze entrance
    static void paintNames();     // names over doors and on roofs
    static void paintNotices();   // show bill, map of the park, concert posters, flags
    // ---- shared bits of plaza furniture ----
    void hoop(vec3 c, vec3 u, vec3 v, float R, float r, int seg = 28);
    void umbrella(vec3 p, unsigned c, float r = 1.3f);
    void railings(vec3 a, vec3 b, float h, Finish f, bool solid = true);  // iron fence of spear-headed bars

    // ---- Meridian Center: three blocks of limestone slabs round a sunken rink ----
    void rock(const Block &b);
    void rink();
    // Small rounded tree or bush of leaf cards for tubs, terraces and roof gardens.
    void shrub(vec3 p, float h, unsigned c, int seed, int n = 90);
    // Five-sided cards of leaves scattered through a shell, each with one picture of a branch.
    void leaves(vec3 c, vec3 h, int n, float s0, unsigned col, Rng &r);
    void musicHall();
    void bench_(float x, float z, float yaw);
    void studios();
    // ---- the cathedral: twin spires on Fifth, nave, transept, lady chapel ----
    Finish marble(float q = 1) const { return S(rgb(0xc4bfb2) * q, M_STONE, .8f, 0, .35f); }
    // Square turret or pinnacle with a crocketed point.
    void pinnacle(vec3 p, float w, float h, float tip);
    void gothicWindow(MB &w, float cx, float y0, float hw, float spring, float rise);
    void gable(MB &w, float x0, float x1, float y0, float h, float z, Finish f, bool cope = true);
    void patrick(const Block &b);

    // ---- the museum: white marble and glass on 53rd, a sculpture garden behind, a sliver of a tower ----
    void moma(const Block &b);
    // Red steel plates bolted into an arching beast.
    void stabile(vec3 p, float h, unsigned c);
    // ---- Grand Terminal, the raised drive round it, and the slab tower at its back ----
    static constexpr float DK = 6.4f;  // height of the raised roadway
    // Straight wedge of roadway from height ya to yb along +z or -z, with parapets that slope with it.
    void rampLeg(float x0, float x1, float z0, float z1, float ya, float yb, bool wallW, bool wallE);
    void deckBox(float x0, float x1, float z0, float z1, bool beams = false);
    void terminal(const Block &b);
    void overpass(float z0, float z1);  // building across the street, seen from below as a lit tunnel
    // The viaduct was never finished on this side: a skewed stub of roadway ends in mid-air over 42nd Street, and somebody has left a ramp on it.
    void stub();
    void slabTower(Finish st, Finish dk);

    // ---- the gatehouse: an ornate tower sitting astride Park Avenue, traffic running through its base ----
    // Each side of the avenue is its own tile and builds its own half of the base; the western one also carries the tower.
    void gate(const Block &b);
    // ---- the steel-crowned tower, 319 m to the tip of its needle ----
    void crown(const Block &b);

    // ---- the silver tower on stilts with its sloping top, a court cut into its corner, the angular church, the market hall ----
    void slant(const Block &b);

    // ---- two slabs across Park Avenue: green glass over an open courtyard, and bronze behind a fountain plaza ----
    void lever(const Block &b);

    // ---- the chateau hotel on its fountain square ----
    void hotel(const Block &b);
    // Horse and open carriage waiting for a fare.
    void carriage(vec3 p, float yaw, int seed);

    // ---- the concert hall, the needle beside it, the tea room and the black wedge ----
    void hall(const Block &b);

    // ---- the circle: a column in the middle of the traffic, a curved white museum piece, the big hotel sign over the park ----
    void circle(const Block &b);
    // ======== Central Park =================================================
    // The plan. Every path is a smoothed centre line with a width. A one-metre map made from them tells the ground what it is paved with and the trees where
    // not to stand.
    static vec2 mid(vec2 a, vec2 b, float t) { return a + (b - a) * t; }
    struct Way {
      float w;
      bool road;
      std::vector<vec2> p;
    };
    static std::vector<Way> plan();
    static const std::vector<Way> &ways();
    enum { PATH = 1, ROAD = 2, KEEP = 4 };  // KEEP: no trees
    struct Raster {
      static constexpr int NX = 508, NZ = 500;
      std::vector<uint8_t> c;
      Raster();
      int at(float x, float z) const;
    };
    static const Raster &raster();
    static float lawn(float x, float z);  // below 1 on the open meadows
    // Rock outcrops: x, z, radius, height.
    static const std::vector<vec4> &rocks();

    vec4 cell{0, 0, 0, 0};  // the park tile being built: x0 x1 z0 z1
    bool in(float x, float z) const { return x >= cell.x && x < cell.y && z >= cell.z && z < cell.w; }
    static float gy(float x, float z) { return inPark(x, z) ? terrainY(x, z) : CURB; }
    static vec3 on(float x, float z, float h = 0) { return {x, gy(x, z) + h, z}; }

    void ground();
    float dist2(vec2 c) const { return in(c.x, c.y) ? 0.f : 2.f; }
    void strips();
    // Places taken by a raised structure, where the terrain is not the walking surface.
    static bool built(float x, float z);

    // ---- trees ----
    // Baked rather than instanced so that a thousand can stand at once: a tapering trunk, a few limbs and big cards of leaves. kind 0 spreading, 1 elm, 2 fir.
    void bigTree(float x, float z, float h, unsigned leaf, int seed, int kind);
    // Fallen leaves: small cutout cards lying on the slope, thickest near (x, z).
    void litter(float x, float z, float s, unsigned c, Rng &r);
    static unsigned autumn(Rng &r, float x, float z);
    void woods();

    // ---- schist ----
    void outcrop(vec4 q, int seed);  // tilted slabs, each a little smaller than the one below; drawn exactly as they collide
    void launchRock();               // a whaleback of bare rock beside the drive: run up it with enough speed and it throws you

    // ---- the pond: stone arch bridge between two rocky points, jetty, boats, birds ----
    void bridge();
    void rowboat(vec3 p, float yaw, unsigned c);
    void bird(vec3 p, float yaw, bool swan, unsigned c = 0xf4f2ea);
    void shore();  // boat hire on the west bank, reeds and stones round the edge

    // ---- the Saucer: an old skating rink poured into a bowl ----
    void saucer();

    // ---- the mall's end: a stone terrace, two flights of steps, the angel's fountain below ----
    void terrace();

    // ---- the small landmarks ----
    void carousel();
    void bandshell();
    void obelisk();
    void folly();                                       // a toy castle on the park's highest rock
    void zoo();                                         // brick quadrangle by the avenue: gate, clock tower, pool with sea lions
    void plaza(vec3 c, float R, vec3 foot, float yaw);  // a round stone platform with one step and a ramp from the corner
    void corners();                                     // what stands at the park's two southern corners
    void ballfield();                                   // dirt diamond with chalk lines and a wire backstop

    // ---- the edge: roads, sidewalk, boundary wall, and what faces the park across the avenues ----
    void border();
    static bool wallAt(bool ew, float x, float z);
    void north(float x0, float x1);  // green hoarding across the park where the map ends, and more park behind it

    void park(vec4 c);
    static int surface(float x, float z);
    bool block(const Block &b);
  };
  void paintEast() { East::paint(); }
  bool eastNear(const Block &b) { return East(*this, true).block(b); }
  bool eastFar(const Block &b) { return East(*this, false).block(b); }
  void parkNear(float x0, float x1, float z0, float z1) { East(*this, true).park({x0, x1, z0, z1}); }
  void parkFar(float x0, float x1, float z0, float z1) { East(*this, false).park({x0, x1, z0, z1}); }
  static int parkSurf(float x, float z) {
    return East::surface(x, z);
  }  // what the park is paved with at a point: roads asphalt, paths concrete, the rest grass
  // Rolling ground as a grid of the given step.
  void hills(float x0, float x1, float z0, float z1, float step);
  bool specialNear(const Block &b);
  bool specialFar(const Block &b) { return b.special != BK_CITY && (westFar(b) || eastFar(b)); }
  // ---- the river, the bridge and New Jersey --------------------------------
  // A line through the world with distances and sideways vectors; roads, railings and cables are swept along it.
  struct Way {
    std::vector<vec3> p, s;
    std::vector<float> d;
    float len_ = 0;  // s: unit vector to the right of travel, stretched on the outside of bends so that offsets stay parallel
    explicit Way(std::vector<vec3> q);
    vec3 at(float q, vec3 *dir = nullptr) const;
    vec3 off(size_t i, float o, float y = 0) const { return p[i] + s[i] * o + vec3{0, y, 0}; }
    // Distance on the map from a point to the line; y gets the height there.
    float dist(vec3 q, float *y = nullptr) const;
  };
  // Rectangular bar between two points: w across (level), h upright.
  static void strut(MB &m, vec3 a, vec3 b, float w, float h, bool caps = false);
  // Single flat strip between two points, for things seen from afar.
  static void strip(MB &m, vec3 a, vec3 b, vec3 n, float w);
  // Collision under a sloping line from a to b: the top runs from a.y + up to b.y + up, the underside is down below the lower end.
  int slope(vec3 a, vec3 b, float hw, float down, float up, int surf, bool thin = false, float grow = 0);
  // A strip of surface between two offsets to the right of a line.
  void ribbon(const Way &w, size_t i0, size_t i1, float a, float b, float y, Finish f);
  // Wall swept along a line: th thick, from y0 to y1 above it.
  void wall(const Way &w, size_t i0, size_t i1, float o, float th, float y0, float y1, Finish f, Finish cap);
  // Painted line along a road; dash > 0 breaks it into dashes with gaps.
  void stripe(const Way &w, float s0, float s1, float o, float wd, unsigned c, float dash = 0, float gap = 0, float y = .016f);
  // Four-cornered plate of thickness th, corners counter-clockwise seen from its top.
  static void plate(MB &m, vec3 a, vec3 b, vec3 c, vec3 d, float th);
  // Rows of windows on a wall. o: bottom left, r: along it, n: out of it.
  void panes(vec3 o, vec3 r, vec3 n, float w, int nx, int ny, float ww, float wh, float y0, float fh, int seed, unsigned trim = 0);
  // Ship's hull, stern at local x = 0 and bow at x = L; heights are the world's. Red below the waterline.
  static void hull(MB &m, float L, float B, float yd, float rake, Finish paint, unsigned boot, int n, float full = .66f, float sheer = 0, float stern = .8f);
  static void deckTop(MB &m, float L, float B, float y, float full, float stern, float sheer, int n);
  // Six-cornered solid for a hull; p, yaw as the mesh's transform.
  void hullSolid(vec3 p, float yaw, float L, float B, float y1, int surf = SF_METAL);
  // ---- the Hudson Bridge ----  steel towers, two pairs of cables, a stiffening truss, and the approach viaduct over W 57th Street
  static constexpr unsigned STEEL = 0x74868c, STEEL2 = 0x5d6f76;
  static constexpr float CAB_E = -463, CAB_W = -1352, TOWER_TOP = 116, CAB_GAP = .78f, CAB_R = .40f;
  static float cableY(float x);  // centre of the main cables
  static float cableZ(float x);  // how far from the centre line; the planes lean out to the towers
  static bool mouth(float s, float x) { return s > 0 ? x > -559 && x < -535 : x > -566 && x < -550; }  // where a ramp breaks through the side of the deck
  static bool merge(float s, float x) { return s < 0 && x > -590 && x <= -566; }  // no kerb here: cars from the ramp swing wide into the slow lane
  static float trussDepth(float x) { return x > BR_X1 ? 0.f : x > BR_TOWER_E ? 2.4f : 5.6f; }
  Way deckWay(float x0, float x1) const;  // the deck from x1 west to x0, cut finely where it curves and at the ramps
  // The bare steel of one tower. fine: every member as a box, else flat strips on the outside faces.
  void tower(float tx, bool fine);
  // Rungs on a wall that a swimmer can climb (Player::climbOut). p at the foot, yaw points away from the wall, h: height.
  void ladder(vec3 p, float yaw, float h);
  void roadSignBoard(vec3 a, vec3 r, float h, vec4 uv, float depth = .10f);
  // Truss across the road carrying signs. x0, z0..z1: feet; y: road level; face -1 reads for traffic heading west (east side of the truss), +1 for traffic
  // heading east.
  void gantry(float x, float y, float z0, float z1, const std::vector<std::pair<vec2, vec4>> &west, const std::vector<std::pair<vec2, vec4>> &east);
  void bridgeNear(float x0, float x1);
  // Steel below the road, and what holds up the approach.
  void under(float x0, float x1, bool fine);
  void cables(float x0, float x1, bool fine);
  // Masonry that takes the pull of the cables: a pierced block on the Manhattan shore, a bunker in the Palisades.
  void anchorages(float x0, float x1, bool fine);
  void bridgeFar(float x0, float x1);
  // ---- the interchange beside the eastern tower ----
  // Builds the parts of the three ramps whose middle lies between z0 and z1.
  void ramps(float z0, float z1, bool fine);
  // ---- the Manhattan side of the river: 12th Avenue, the promenade, the piers and what is tied up at them ----
  static constexpr float PROM = -466, KERB12 = -453;
  static float bikeX(float z) { return lerp(-457.4f, -466.5f, smooth(58, 26, fabsf(z - BR_Z))); }  // the bike path swings through the arch of the anchorage
  // Timber-edged pier from the bulkhead west to x1. Solid down to the riverbed, so a swimmer meets a wall and looks for a ladder.
  void pier(float x0, float x1, float z0, float z1, bool fine, Finish top, float y = CURB, bool curb = true);
  // A pile that is all that is left of a pier.
  void stumps(float x0, float x1, float z0, float z1, int seed, bool fine);
  // Long shed with a shallow roof along x. Doors on the shore end; windows down both sides.
  void shed(float x0, float x1, float z0, float z1, float y, float h, unsigned wall, unsigned roof, bool fine, bool flat_ = false);
  // Roll-up doors in a wall. o: foot of the wall, r: along, n: out.
  void docks(vec3 o, vec3 r, vec3 n, float w, int k, float dw, float dh, int tag = -1);
  void say(int k, vec3 a, vec3 r, float h, float emis = .05f) { sign(a, r, {0, h, 0}, tSay[k], emis); }
  void lawn(float x0, float x1, float z0, float z1, float y);
  // Leafy crown for planting in numbers: a few hundred vertices near, one blob far away.
  void grove(float x, float y, float z, float h, unsigned leaf, int seed, bool fine);
  static unsigned fall(Rng &r);
  // Swept-wing carrier jet, nose +x. kind: 0 twin-tail fighter, 1 single-tail attack plane.
  void jet(vec3 p, float yaw, int kind, bool fine);
  void helicopter(vec3 p, float yaw, unsigned c, unsigned trim, bool fine);
  // Passenger boat with glazed decks, bow +x, stern at p. decks: how many; name: sign on its side, or -1.
  void tourBoat(vec3 p, float yaw, float L, float B, int decks, unsigned hullC, unsigned band_, int name, bool fine);
  void container(MB &m, vec3 lo, bool alongX, unsigned c, int tag, float L = 12.2f);

  // USS Vigilance: flight deck 15 m above the river, reached by a long ramp from the pier; a stunt jump over the bow.
  void carrier(bool fine);
  void submarine(vec3 p, bool fine);
  // Delta-winged airliner of another age, on a barge.
  void airliner(vec3 p, float yaw, bool fine);
  // The cruise ship at the passenger terminal.
  void liner(bool fine);
  // A sand barge moored off the end of a jump: x1 its near end, L its length. The sand runs up at the far end, so that what lands on it stays on it.
  void landing(float x1, float zc, float L, bool fine);
  // Passenger terminal: a long two-storey shed whose roof is a car park reached by a ramp, with a jump off its river end.
  void terminal(bool fine);
  static unsigned carTint(Rng &r);
  // A parked car whose wheels stand at p.y.
  void parkedAt(vec3 p, float yaw, int kind, unsigned tint);
  void drivingRange(bool fine);
  void lamps(float x, float z0, float z1, float step, float yaw = 0) {
    for (float z = z0; z < z1; z += step) prop(PR_LAMP, {x, 0, z}, yaw);
  }
  void heliport(bool fine);
  void ventTower(vec3 c, bool fine);
  // What stands on or lies at each stretch of the river front. n: the street at its southern end.
  void piers(int n, bool fine);
  // The larger ones, north to south.
  void floatBridge(bool fine);
  void fireBoatPier(const Finish &plank, bool fine);
  void carrierPlaza(bool fine);
  void submarineAndAirliner(bool fine);
  void greenPier(Rng &r, bool fine);
  void harborCruises(const Finish &plank, bool fine);
  void rustyAnchor(const Finish &plank, bool fine);
  void ferryTerminal(const Finish &deck, bool fine);
  void towPound(Rng &r, bool fine);
  // Stretches of a tile where the railing is left open: z ranges.
  static std::vector<vec2> openings(int n);
  void shore(int n, bool fine);
  void shoreNear(int n) { shore(n, true); }
  void shoreFar(int n) { shore(n, false); }
  // ---- New Jersey: the land ----  grid terrain, basalt columns, roads and pavements. Each call draws what lies inside one tile.
  struct Rect {
    float x0, x1, z0, z1;
    bool has(float x, float z) const { return x >= x0 && x < x1 && z >= z0 && z < z1; }
    bool meets(float a, float b, float c, float d) const { return a < x1 && b > x0 && c < z1 && d > z0; }
  };
  // Smooth-shaded patch of the land itself. nx, nz: cells. skip leaves cells out; tint picks the finish from height and slope.
  void ground_mesh(float x0, float x1, float z0, float z1, int nx, int nz, const std::function<float(float, float)> &h,
                   const std::function<Finish(vec3, vec3)> &tint, const std::function<bool(float, float)> &skip = nullptr);
  static Finish earth(vec3 p, vec3 n);
  static Finish dirt(vec3 p, vec3 n);  // bare rock only on the walls of the pit, not on banked earth beside the track
  void grass(float x0, float x1, float z0, float z1, float y, unsigned c = 0x687a40);
  // Level ground cut to the tile, in pieces small enough for exact depth.
  void floor_(const Rect &t, const Rect &r, float y, Finish f);
  // A sign that stands free above a roof: printed in front, grey sheet metal behind.
  void board(vec3 a, vec3 r, vec3 u, vec4 uv, float emis);
  // The part of a rectangle inside the tile, as a pavement slab with solid and kerb. bed: an inner rectangle with a ground of its own.
  void slabIn(const Rect &t, float x0, float x1, float z0, float z1, float y, Finish top, bool fine, const Rect *bed = nullptr, Finish soil = Finish());
  // Asphalt with paint. A straight road along x or z on level ground, cut to the tile. gaps: junctions along it, where no lines are drawn.
  void street_(const Rect &t, vec3 a, vec3 b, float hw, const std::vector<float> &gaps, bool fine);
  // Jersey-side fittings: a wooden pole with cross-arm, transformer and street lamp; wires run to the next one.
  void utility(vec3 p, float yaw, bool lampOn, int seed);
  void poleLine(const Rect &t, vec3 a, vec3 b, float yaw, int seed, const std::vector<float> &gaps);

  // ---- cliff and bank ----
  // Upright basalt columns in front of the brink: six-sided posts whose tops step down toward the river.
  void columns(const Rect &t, bool fine);
  static float cliffFace(float z) { return fabsf(terrainY(brink(z) + 4.2f, z) - NJ_Y); }  // how far the land has fallen just east of the brink
  static bool hitsRoad(float x, float z, float r);
  void bank(const Rect &t, bool fine);
  // Woods on level ground, with clearings full of brambles.
  void woods(const Rect &t, float x0, float x1, float z0, float z1, float y, float gap, bool fine);
  // ---- the quarry with its dirt track ----
  void quarry(const Rect &t, bool fine);
  void digger(vec3 p, float yaw);
  // ---- Palisade Heights ----  the town on the plateau
  void blk(vec3 lo, vec3 hi, Finish f, bool fine, int surf = SF_CONCRETE, int skip = 4);
  // Sedan or van made of a few dozen faces, for car parks. p is the ground, nose +x.
  void tinCar(vec3 p, float yaw, int kind, unsigned tint, bool fine);
  // Clapboard: overlapping strips, each a little proud at its lower edge. width(y) narrows the wall under a gable. Far away it is one face.
  void clap(vec3 o, vec3 r, vec3 n, float w, float y0, float y1, unsigned c, bool fine, float gable = 0);
  // Pitched roof over a w (z) x d (x) box in the current frame, ridge along x or z.
  static void roof2(MB &m, float x0, float x1, float z0, float z1, float y, float h, bool ridgeX, float ov, Finish f);
  // A dwelling. p: middle of the front wall on the ground, yaw: the way it faces.
  void house(vec3 p, float yaw, int seed, bool fine);
  // One lot: lawn, path, drive, fence, planting, and the house on it. p: middle of the lot's street edge; w: frontage; D: depth.
  void lot(vec3 p, float yaw, float w, float D, int seed, bool fine);
  // Fills a block with dwellings along all four sides. faces: bit 0 north, 1 south, 2 west, 4... east.
  void homes(const Rect &t, Rect b, int id, bool fine, int faces = 15);
  // Lot surface of asphalt with stalls. rows along x; cars fill a share of the stalls.
  void carPark(const Rect &t, Rect b, float y, float full, int seed, bool fine, std::vector<float> rowsZ);
  void poleSign(vec3 p, float yaw, float w, float h, vec4 uv, float up, bool fine);

  // ---- places with a name ----
  void tollPlaza(const Rect &t, bool fine);
  static constexpr float ARM_L = 3.7f;
  void tollArm();

  void gasStation(const Rect &t, vec3 c, bool fine);  // canopy, four pumps, a small shop; the forecourt opens to the south and east
  void motel(const Rect &t, vec3 c, bool fine);       // two storeys of doors round a pool, and a sign that can be read from the bridge
  void diner(const Rect &t, vec3 c, bool fine);       // stainless steel railway-car diner with neon bands
  void carWash(const Rect &t, vec3 c, bool fine);     // a tunnel one can really drive through, along x
  // Row of shops under one roof, facing +z, with an arcade in front.
  void stripMall(const Rect &t, vec3 c, float w, bool fine);
  // Two- and three-storey brick shops shoulder to shoulder. o: left end of the front, r: along the front, n: toward the street.
  void mainStreet(const Rect &t, vec3 o, vec3 r, vec3 n, float L, int seed, bool fine);
  void church(const Rect &t, vec3 c, bool fine);  // brown stone, a square tower with a green spire on the street side
  void townTower(vec3 c, bool fine);              // municipal water tower with the town's name
  void fireHouse(const Rect &t, vec3 c, bool fine);
  // A concrete skate park behind the fire house: a spine and two quarter pipes, a pyramid with a ledge and rails, a wall to ride and a gap between two decks.
  void skatePark(const Rect &t, vec3 c, bool fine);
  // Ball field with a backstop, a court with hoops, and a concrete drainage bowl skaters have claimed.
  void ballPark(const Rect &t, Rect b, bool fine);
  void bodyShop(const Rect &t, Rect b, bool fine);  // repair garages, a used car lot under bunting, junked cars behind
  // A flyover the highway department never finished: up, a broken edge, a gap, and a stump to land on.
  void overpass(const Rect &t, bool fine);
  // The mud round the flyover: spoil heaps, pipes, a cabin and a digger nobody has started since the money ran out.
  void site(const Rect &t, bool fine);
  // Terrace on the cliff edge with the whole of Midtown in front of it.
  void lookout(const Rect &t, bool fine);
  void greenGantry(const Rect &t, bool fine);

  // ---- everything on one tile of the Jersey side ----
  void jersey(const Rect &t, bool fine);
  // Its parts. px1: the eastern edge of the tile or of the plateau; sts: where the cross streets are.
  void jerseyCountry(const Rect &t, float px1, bool fine);
  void jerseyStreets(const Rect &t, const std::vector<float> &sts, bool fine);
  struct Bk;
  static std::vector<Bk> townBlocks();
  void townBlock(const Rect &t, const Bk &q, bool fine);
  void brinkRailing(const Rect &t, bool fine);
  void brinkJump(bool fine);                                         // the end of Duer Place, a ramp over the edge
  void townFurniture(const Rect &t, const std::vector<float> &sts);  // poles with wires, lamps, trees, hydrants and benches along the streets
  void jerseyNear(float x0, float x1, float z0, float z1) { jersey({x0, x1, z0, z1}, true); }
  void jerseyFar(float x0, float x1, float z0, float z1) { jersey({x0, x1, z0, z1}, false); }
  // ---- the low bank of the Jersey side: piers, marina, works, export terminal; and what can be seen beyond ----
  void sailBoat(vec3 p, float yaw, float L, int seed, bool fine);
  void crane(vec3 p, float H, float reach, bool fine);  // ship-to-shore gantry; its boom points along +x
  // Export terminal on the landfill. A painted square with a sign marks where cars for shipping are left (NJ_YARD).
  void yard(const Rect &t, bool fine);
  void lowBank(const Rect &t, bool fine);
  void boxcar(vec3 p, unsigned c, int name);
  // A house of the towns nobody can reach: four walls, a pitched roof.
  void gabled(MB &m, Rng &r, vec3 p);
  // The Jersey side ends at a highway noise wall: concrete panels between posts that step with the ground, creeper and paint on some of them. The two roads
  // that meet it are closed off.
  void noiseWall(const Rect &t, bool fine);
  // Everything past the edge of play: more plateau, refinery flares, ridge lines, the far shores up and down the river. One call for the whole map.
  void horizon();

  // ---- the East River front ----
  void east(int n, bool fine);
  // The World Council: a marble-ended glass slab, a low hall with a saucer dome, a row of flags. Built tile by tile between 43rd and 48th Streets.
  void council(int n, bool fine);
  void fountainAt(vec3 c);
  void eastNear(int n) { east(n, true); }
  void eastFar(int n) { east(n, false); }
  // ---- printed matter: two atlas pages ----
  inline static vec4 tGreen[16], tLine[4], tStars, tSay[64], tTown[32], tRoad[8];
  // Highway sign: green (or another colour) with a white border. lines: text, size, and an optional shield before it.
  static void highway(Paint &p, unsigned bg, std::vector<std::pair<const char *, float>> lines, const char *foot = nullptr);
  static void arrow(Paint &p, unsigned c, float x, float y, float s, float a);
  inline static vec4 tStop;
  void paintJersey();
  void waterFar();
};
