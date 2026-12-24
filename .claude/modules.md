# Phase 2 reference: where to cut, and traps (from four readers of the original file, commit 844c4c4)

Line numbers are those of the ORIGINAL `git show 844c4c4:gridlock.cpp`. `lines | file | holds`.

## Core, render, map
78-392 | core/math.h | vectors, matrices, Rng, fmt, keys, Input, gTime
395-684 | render/mesh.h | materials, vertices, Finish, MB mesh builder
686-1370 | render/shaders.cpp | all GLSL strings
1372-1940 | render/gpu.h/.cpp | shader programs, culling, Veil, mesh cooking, GpuMesh, targets
1942-2162 | render/environment.h/.cpp | View, Env, sky colours, Light, FrameU
2164-3496 | render/renderer.h/.cpp | Renderer
3497-3660 | render/atlas.h/.cpp | fonts, Paint, Atlas (the port adds Type and Canvas here)
3662-3817 | render/ui.h/.cpp | HUD glyphs, text, shapes, screen words
3819-4337 | map/map.h/.cpp | grid, bridge, ramps, New Jersey, terrain, blocks
4339-4889 | map/roads.h/.cpp | roads, lanes, junctions, signals, routing, RoadMap
4891-5181 | vehicles/signs.cpp | CarSigns, LawSigns

## World (Kit is one class of about 427 methods; only bodies move, all declarations stay in world/kit.h)
5183-5427 | world/world_types.h | Solid, Rail, Ground, Emitter, Shop, PropKind, Prop, PROPS
5428-5796 | world/kit_core.cpp | collision, slabs, rails, mesh helpers, Sheet packing
5797-7582 | world/kit_furniture.cpp | prop sign art, street furniture, party dressing
7583-8104 | world/kit_cars.cpp | parked car meshes
8105-9419 | world/kit_facade.cpp | shop table, window art, facades, storefronts
9420-10027 | world/kit_oldblock.cpp | plaza, park, skate block
10028-10480 | world/city_art.cpp | fascias, shows, hotels, street names
10481-11506 | world/city_plan.cpp | sides, corners, signals, lots, ground-floor modules
11507-12907 | world/city_buildings.cpp | ground floors, roofs, plazas, parking
12908-13990 | world/city_streets.cpp | furnish, pavement, roads, near/far, map edge
13991-15162 | world/west_kit.cpp | w* helpers, paintWest
15163-15981 | world/west_times_square.cpp | Times Square, Empire State
15982-16799 | world/west_34th.cpp | Herald Square, arena, post office, bus terminal
16800-17555 | world/west_bryant.cpp | library, Bryant Park, convention hall, dispatcher
17556-18688 | world/east_kit.cpp | East helpers and art
18689-19479 | world/east_midtown.cpp | Meridian Center, cathedral, museum
19480-20886 | world/east_towers.cpp | Grand Terminal, towers, hotel, circle
20887-22388 | world/central_park.cpp | Central Park, dispatchers
22389-23306 | world/bridge.cpp | Way, sweeps, Hudson Bridge, ramps
23307-24513 | world/waterfront.cpp | piers, ships, heliport, shore
24514-25503 | world/jersey_land.cpp | terrain, cliff, quarry, houses
25504-26676 | world/jersey_places.cpp | toll, motel, diner, town, jersey tile
26677-27729 | world/jersey_bank.cpp | low bank, horizon, East River, paintJersey
27730-28441 | world/world.h/.cpp | Tile, Slots, World, streaming, EventBus, lanternLights
28442-29908 | characters/person.cpp | skeleton, Look, Skin, drawPerson
29909-30891 | characters/poses.cpp | board, poses, walking, clips

## Vehicles, audio, driving
30892-31202 | vehicles/types | specs, dent pool, wheel geometry, Vehicle, VehS
31203-31589 | vehicles/car_skin | CarDef, BodySkin, Pen, CarModel
31590-34350 | vehicles/car_build | one struct; divide at 32515 (defOf) and 32959 (models)
34351-34918 | vehicles/car_art | wheels, CarArt, Garage declaration
34919-35138 | core/snap.h | Snap and Hero
35139-35846 | render/fx | particles, tyre marks, glows
35847-35925 | ui/dash.h | HUD messages
35926-37635 | vehicles/bike_art | bike geometry, rig, meshes
37636-37988 | characters/ragdoll | vehicle ray tests, limp bodies
37989-38535 | audio/synth | Sfx list, filters, Foley
38536-38998 | audio/tape_voice | Tape, Mouth
38999-39811 | audio/noises | city one-shots
39812-40337 | audio/engines | motors, horns, Ride, sirens
40338-41037 | audio/studio | radio instruments
41038-42148 | audio/band | stations and songs
42149-43207 | audio/mixer | Radio, Scene, Post, Mixer
43208-43403 | audio/audio | game-side sound, workers, device
43404-44162 | audio/ears | what the camera hears
44163-44606 | physics/contacts | Hull, links, Shell, contacts
44607-45250 | physics/bend | bending, debris, impulses
45251-45528 | physics/driving | tyres, engine, driveCar
45529-45988 | physics/damage | damage, vehicle tick, snapshots
45989-47684 | physics/bike_sim | motorcycle and BMX physics
47685-48455 | characters/riders | seated poses, helmets, Garage::draw
48456-49264 | vehicles/pilot | road search, computer drivers

## Life, player, game, screens
49266-49772 | life/speech_walknet | spoken lines, pavement network
49773-50331 | life/people_art | carried items, dogs, pigeons, distant people
50332-53474 | life/life | crowd struct; cut at 51866 and 52822
53475-53668 | traffic/traffic.h | traffic declarations
53669-53862 | police/police.h | police declarations, looks
53863-55439 | skate/skater | board physics, tricks, grinding, scoring
55440-57843 | player/player | on foot, swimming, fighting, entering, driving
57844-59739 | police/police.cpp | behaviour, dispatch, helicopter
59740-60102 | skate/skater_pose | skater animation
60103-60379 | world/harbor_lots | ships, parked stealable vehicles
60380-61580 | replay/recorder + replay | state history, shot planning
61581-62094 | camera/cameras | chase and mode cameras
62095-62781 | replay/stunts | car hits people, bike tricks, replay moments
62782-64896 | traffic/traffic.cpp | driving, junctions, signals
64897-65958 | pickups/places | beacons, shops, tapes, ramps
65959-66320 | missions/cast | characters, driver helper, races
66321-67137 | missions/missions.h | job table, script helpers
67138-68208 | missions/story.cpp | the twelve jobs (one function of 1,069 lines)
68209-68953 | missions/side.cpp | taxi, police, races, export list
68954-69840 | ui/ink | flat drawing, glyph baking
69841-71333 | ui/hud | HUD, key lists, tips
71334-72262 | ui/chart | radar, big map, route
72263-72637 + 73341-73542 | save/saves | file format, writing, applying
72638-73340 | ui/front | title, menus, credits
73544-end | game/game.h + platform/window | loop, window

## Traps
- `static` globals in a header give every .cpp its own copy: make them `extern` + one definition.
- Kit::East (17559-22348) is a nested class (about 110 methods) with names that hide Kit's; keep it nested.
  About 20 methods return nested types and need `Kit::` in the .cpp; default arguments stay in the header.
- Art members (`inline static vec4 t...`) are painted in one group, read in others: leave them in kit.h.
- Shared Kit types: Sheet, BStyle, Op, Fascia, Show, Inn, Side, Spot, Item, Cut, Tier, Lot, Module, Street,
  SignalHead, WWall, Way, Rect; state `farView`, `bayOpen`; constants CAB_E, CAB_W, TOWER_TOP.
- Paint order in World::init decides the atlas layout: keep it.
- Start-up order: NJ_TRACK (4078) calls njCourse(); gHull reads VEH (all literals); CL_* need CK_* in one file.
- W.shut() must run before exit (tile workers use Kit's function statics). Audio: prepare, radio.start, then
  the device; on stop the device first; stop() is final.
- sk8 is built from restPose(), player from skaterLook(): start-up order across files matters.
- chart.job (std::async route search) reads gMap: wait for it before exit.
- Main-thread only: drawPerson and its caches, World::near/ray.
- Longest functions: drawPerson 696 lines, Noises::city 689, paintWest 529, props_ 523, paintWindows 397,
  car 383, BikeArt::sport 359, East::paint 335, BikeArt::chopper 321, city_ 313.
