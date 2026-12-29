#include "runtime.hpp"
#include <cstdlib>
#include <limits>
#include <string>
#include <vector>

using namespace guide;
static int checks;
#define CHECK(expr) do { ++checks; if (!(expr)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#expr); std::exit(2); } } while(false)
static bool nearValue(float a,float b) { return std::abs(a-b)<.0001f; }

static void navigation() {
    Route r;
    const Point start{0,0,1};
    r.points = {start,Point{0,45,1},Point{0,45,1},Point{110,45,1},Point{110,155,1}};
    r.count = 5;
    CHECK(r.measure());
    CHECK(nearValue(r.total(),265));
    CHECK(r.sample(50).x==5);
    CHECK(r.sample(-1).y==0 && r.sample(900).y==155);
    const Point end = r.points[4];
    Settings s;
    Guide g = r.plan(start,20,end,0x218bff,s);
    CHECK(g.turn.side==1 && g.turn.ahead==45);
    CHECK(nearValue(g.turnAlpha,.42f));
    CHECK(g.second.side==-1 && g.second.ahead==155 && nearValue(g.secondAlpha,.42f*.65f));
    CHECK(nearValue(g.pinAlpha,.42f));
    CHECK(r.plan({20,45,1},50,end,0,s).turn.side==-1);
    CHECK(r.plan({20,45,1},3,end,0,s).turn.side==-1);
    CHECK(!r.plan({110,154,1},10,end,0,s).pinAlpha);
    for (bool driving : {true,false}) {
        const auto opacityAt=[&](float metres) {
            return r.plan(end-Point{0,metres,0},10,end,0,s,driving).pinAlpha;
        };
        CHECK(nearValue(opacityAt(120.f),s.opacity));
        CHECK(nearValue(opacityAt(100.f),.75f*s.opacity));
        for (float distance : {80.f,60.f,30.f})
            CHECK(nearValue(opacityAt(distance),.5f*s.opacity));
        CHECK(opacityAt(29.f)<.5f*s.opacity);
        CHECK(nearValue(opacityAt(18.5f),.25f*s.opacity));
        CHECK(opacityAt(7.5f)>0.f && opacityAt(7.5f)<.001f);
        CHECK(!opacityAt(7.f) && !opacityAt(6.f));
    }
    CHECK(r.plan({0,0,40},20,end,0,s).pinAlpha && !r.plan({0,0,40},20,end,0,s).turnAlpha);
    CHECK(!r.plan(start,20,end,0,s,false).turnAlpha && r.plan(start,20,end,0,s,false).pinAlpha);
    CHECK(!r.plan({-33,20,1},20,end,0,s).turnAlpha);
    const auto close=r.plan({0,44,1},10,end,0,s);
    CHECK(close.turn.side==1 && nearValue(close.turnAlpha,s.opacity) && close.second.side==-1);
    s.turns = false;
    CHECK(!r.plan(start,20,end,0,s).turnAlpha);
    s.turns = true;
    s.destination = false;
    CHECK(!r.plan(start,20,end,0,s).pinAlpha);
    s.enabled = false;
    CHECK(!r.plan(start,20,end,0,s).turnAlpha);
    r.directionCount = 2;
    r.directions[0] = {0,1,0,0};
    r.directions[1] = {1,2,3,2};
    CHECK(r.next(0,100).side==-1);
    r.directions[1].kind = 7;
    CHECK(!r.next(0,100).side);
    r.directionCount = 0;
    r.points[3] = {4,90,1};
    r.count = 4;
    CHECK(r.measure() && !r.next(0,110).side);
    r.points[3].x = std::numeric_limits<float>::quiet_NaN();
    CHECK(!r.measure());
    r.count = 1;
    CHECK(!r.measure());
    r.count = Route::maxPoints+1;
    CHECK(!r.measure());
    r.count = Route::maxPoints;
    for (int i=0; i<r.count; ++i) r.points[i] = Point{static_cast<float>(i),0,1};
    r.playerAt = 2144;
    float position{};
    CHECK(r.measure() && r.locate({2144.75f,1,1},position) && nearValue(position,2144.75f));
    CHECK(!r.locate({20,0,1},position));
    CHECK(!r.next(2145,80).side);
}

static void speedPreview() {
    Route r{};
    r.points={Point{0,0,1},{0,270,1},{90,270,1},{90,380,1},{400,380,1}};
    r.count=5;
    r.directions={Direction{1,0,3,1},{2,0,4,2},{3,0,3,1},{4,0,7,0}};
    r.directionCount=4;
    CHECK(r.measure());
    const auto at=[&](float kmh,bool driving=true) {
        return r.plan(r.points[0],kmh/3.6f,r.points[4],1,{},driving);
    };
    CHECK(!at(0).turn.side && !at(30).turnAlpha);
    CHECK(at(50).turnAlpha>0 && !at(50).second.side);
    CHECK(at(80).turnAlpha>at(50).turnAlpha && !at(80).secondAlpha);
    CHECK(at(100).turn.side==1 && at(100).second.side==-1 && at(100).secondAlpha>0);
    CHECK(at(130).secondAlpha>at(100).secondAlpha && at(130).secondAlpha<at(130).turnAlpha);
    CHECK(at(240).second.start==360.f && lookAhead(130.f)==700.f);
    Settings adjusted{};
    adjusted.previewDistance=1.5f;
    CHECK(r.plan(r.points[0],5,r.points[4],1,adjusted).turnAlpha>0.f);
    CHECK(lookAhead(100,adjusted.previewDistance)==700.f);
    adjusted.previewDistance=.5f;
    CHECK(!r.plan(r.points[0],30,r.points[4],1,adjusted).turn.side);
    adjusted.previewDistance=1.f;
    adjusted.secondTurn=false;
    const auto single=r.plan(r.points[0],30,r.points[4],1,adjusted);
    CHECK(single.turn.side==1 && !single.second.side && !single.secondAlpha);
    CHECK(!at(100,false).turn.side && !at(100,false).secondAlpha && at(100,false).pinAlpha>0);
    // Two instruction entries on a single bend still form just one row.
    r.points[2]={10,280,1};
    r.points[3]={24,280,1};
    r.points[4]={24,390,1};
    r.directions[0].span=2;
    CHECK(r.measure() && at(130).second.start==r.at[3]);
    std::printf("Speed preview, 0/50/100/200 km/h: %.0f/%.0f/%.0f/%.0f m. Two distinct turns.\n",
        lookAhead(0),lookAhead(50/3.6f),lookAhead(100/3.6f),lookAhead(200/3.6f));
}

static void config() {
    wchar_t file[1024]{};
    CHECK(GetFullPathNameW(L"build\\mock\\test.ini",1024,file,nullptr));
    wchar_t absent[1024]{};
    CHECK(GetFullPathNameW(L"build\\mock\\absent.ini",1024,absent,nullptr));
    auto defaults = readSettings(absent);
    CHECK(defaults.enabled && defaults.mapColor && defaults.turns && defaults.destination);
    CHECK(nearValue(defaults.opacity,.42f));
    CHECK(defaults.secondTurn && defaults.clearWaypoint);
    CHECK(defaults.arrowSize==1 && defaults.previewDistance==1 &&
          defaults.beaconWidth==1 && nearValue(defaults.beaconOpacity,.62f));
    auto set = [&](const wchar_t* name,const wchar_t* value) {
        CHECK(WritePrivateProfileStringW(L"RouteGuide",name,value,file));
    };
    set(L"Enabled",L"0"); set(L"ShowTurns",L"0"); set(L"ShowDestination",L"0");
    set(L"UseMapColor",L"0"); set(L"OpacityPercent",L"21");
    set(L"WaypointColor",L"1c98aF"); set(L"MissionColor",L"000011");
    auto custom = readSettings(file);
    CHECK(!custom.enabled && !custom.turns && !custom.destination && !custom.mapColor);
    CHECK(custom.waypoint==0x1c98af && custom.mission==0x11 && nearValue(custom.opacity,.21f));
    for (auto v : {L"101",L"-1",L"faint",L"8%",L""}) {
        set(L"OpacityPercent",v);
        CHECK(nearValue(readSettings(file).opacity,.42f));
    }
    set(L"MissionColor",L"Z12345");
    CHECK(readSettings(file).mission==defaults.mission);
    set(L"OpacityPercent",L"0");
    CHECK(readSettings(file).opacity==0);
    set(L"OpacityPercent",L"100");
    CHECK(readSettings(file).opacity==1);
    set(L"ShowSecondTurn",L"0"); set(L"ClearWaypointOnArrival",L"0");
    set(L"ArrowSizePercent",L"50"); set(L"PreviewDistancePercent",L"150");
    set(L"BeaconWidthPercent",L"25"); set(L"BeaconOpacityPercent",L"100");
    auto scaled=readSettings(file);
    CHECK(!scaled.secondTurn && !scaled.clearWaypoint);
    CHECK(scaled.arrowSize==.5f && scaled.previewDistance==1.5f &&
          scaled.beaconWidth==.25f && scaled.beaconOpacity==1.f);
    set(L"ArrowSizePercent",L"125"); set(L"PreviewDistancePercent",L"50");
    set(L"BeaconWidthPercent",L"200"); set(L"BeaconOpacityPercent",L"1");
    scaled=readSettings(file);
    CHECK(scaled.arrowSize==1.25f && scaled.previewDistance==.5f &&
          scaled.beaconWidth==2.f && nearValue(scaled.beaconOpacity,.01f));
    set(L"ShowSecondTurn",L"2"); set(L"ClearWaypointOnArrival",L"-1");
    set(L"ArrowSizePercent",L"49"); set(L"PreviewDistancePercent",L"151");
    set(L"BeaconWidthPercent",L"201"); set(L"BeaconOpacityPercent",L"0");
    scaled=readSettings(file);
    CHECK(scaled.secondTurn && scaled.clearWaypoint);
    CHECK(scaled.arrowSize==1 && scaled.previewDistance==1 &&
          scaled.beaconWidth==1 && nearValue(scaled.beaconOpacity,.62f));
}

// Only the documented fields of a synthetic GPS table and PE header exist here.
// The mock DLL in build/mock only forwards calls from the actual release ASI.
namespace sim {
static Addr image{};
alignas(16) static unsigned char slots[gps::stride*gps::slots]{};
static Direction turns[] = {{0,1,0,0},{1,1,2,1},{2,0,7,0}};
template<class T> void put(Addr where, const T& value) {
    std::memcpy(reinterpret_cast<void*>(where),&value,sizeof(value));
}
static Addr table() { return reinterpret_cast<Addr>(slots); }
static void layout() {
    image = reinterpret_cast<Addr>(VirtualAlloc(nullptr,imageSize,MEM_RESERVE,PAGE_READWRITE));
    CHECK(image);
    for (Addr off : {Addr{},gps::managerRef,gps::managerOffset,gps::worldGroups}) {
        CHECK(VirtualAlloc(reinterpret_cast<void*>(image+off),512,MEM_COMMIT,PAGE_READWRITE));
    }
    IMAGE_DOS_HEADER dos{};
    dos.e_magic = IMAGE_DOS_SIGNATURE;
    dos.e_lfanew = 128;
    IMAGE_NT_HEADERS64 nt{};
    nt.Signature = IMAGE_NT_SIGNATURE;
    nt.FileHeader.TimeDateStamp = gameBuild;
    nt.FileHeader.Machine = IMAGE_FILE_MACHINE_AMD64;
    nt.OptionalHeader.Magic = IMAGE_NT_OPTIONAL_HDR64_MAGIC;
    nt.OptionalHeader.SizeOfImage = imageSize;
    put(image,dos);
    put(image+128,nt);
    put(image+gps::managerRef,image+gps::managerOffset);
    put(image+gps::managerOffset+gps::routes,table());
}
static Addr setRoute(int slot, bool visible=true) {
    std::memset(slots,0,sizeof(slots));
    Addr row = table()+gps::stride*slot;
    const Point p[] = {{0,0,1},{0,46,1},{84,46,1}};
    put(row+gps::nodes,p);
    put(row+gps::size,3);
    put(row+gps::kind,static_cast<unsigned char>(1));
    put(row+gps::shown,visible);
    put(row+gps::position,p[2]);
    put(row+gps::instructions,reinterpret_cast<Addr>(turns));
    put(row+gps::instructionCount,3);
    put(row+gps::color,slot ? 0x0490deb3u : 0x2799c363u);
    return row;
}
static void readCases() {
    Gps<> gpsReader{image};
    Header header;
    Route route;
    CHECK(!gpsReader.header(header));
    for (int i=0; i<4; ++i) {
        auto row = setRoute(i);
        CHECK(gpsReader.header(header) && header.slot==i && header.count==3);
        CHECK(gpsReader.snapshot(header,route) && route.slot==i);
        CHECK(route.directionCount==3 && route.next(0,100).side==1);
        CHECK(nearValue(route.total(),130));
        put(row+gps::size,4);
        CHECK(!gpsReader.snapshot(header,route));
        put(row+gps::size,50000);
        CHECK(!gpsReader.header(header));
        put(row+gps::size,-1);
        CHECK(!gpsReader.header(header));
        put(row+gps::size,3);
        put(row+gps::kind,static_cast<unsigned char>(3));
        CHECK(!gpsReader.header(header));
        setRoute(i,false);
        CHECK(!gpsReader.header(header));
    }
    auto row = setRoute(1);
    put(table()+gps::kind,true);
    CHECK(!gpsReader.header(header));
    put(table()+gps::kind,false);
    put(row+gps::instructions,Addr{1});
    CHECK(gpsReader.header(header) && gpsReader.snapshot(header,route) && route.directionCount==0);
    CHECK(route.next(0,100).side==1);
    put(row+gps::nodes,std::numeric_limits<float>::infinity());
    CHECK(!gpsReader.snapshot(header,route));
    put(image+gps::managerRef,Addr{0});
    CHECK(!gpsReader.header(header));
    put(image+gps::managerRef,image+gps::managerOffset);
    put(image+gps::managerOffset+gps::routes,Addr{0x800000000000});
    CHECK(!gpsReader.header(header));
    put(image+gps::managerOffset+gps::routes,table());
}
static unsigned pinRemovals{};
static bool deferRemoval{}, noPinGround{};
static Point movePinDuringRead{};
static bool front=true, playing=true, fading=false, switching=false, seated=true;
static bool passenger=false, automobile=true, alive=true, hasWaypoint=true;
static bool cameraAway=false, missingColor=false, groundBelowFrame=false, previousVehicle=false;
static bool facingEast=false;
static float carSpeed=15.f;
static bool bike=false, walking=false, attached=false, blipExists=true, noAttachmentData=false, topHidden=false;
static Point missionPoint{2,53,1};
static constexpr U32 marker=0x20301;
static Point position{0,0,1}, pin{82,44,0};
static constexpr Cells ped{112,3344}, car{5655,442}, other{112,3345};
static constexpr U64 model=0x45678abcdef11234, bikeModel=0x74c429dde950bc5;
static U64 extraKind{};
static bool airborne{},waterHere{};
static float seaLevel{},floorZ=.70f;
static Point cameraPos{};
static int cameraLookups{}, classifierCalls{};
static U64 vehicleModel() {
    // All simulated models use 64-bit keys. Keep the low 32 bits the
    // same across vehicle changes so narrowing a model cannot pass.
    if (extraKind) return model^(extraKind<<32);
    if (bike) return bikeModel;
    return automobile ? model : model ^ (1ull<<48);
}
static U64 hash, args[8];
static int supplied;
static Cells output{};
// Only the test host provides this native. Any projection by the plugin
// would reintroduce a camera dependency in the marker lifetime.
static constexpr U64 screenNative=0x3374f13934af2850;
static int projected{};
static U64 unavailable{};
static U32 version = gameBuild;
static std::string logText;
static void requireEntity(Cells e,int n) {
    CHECK(supplied==n && args[0]==e.a && args[1]==e.b);
}
// Stand-in for the build's marker pool. This side reads raw bytes at the
// native offsets, independently of the plugin's typed request structure.
constexpr U32 poolSize=64;
alignas(16) static unsigned char records[poolSize][0x50];
alignas(16) static unsigned char objects[poolSize][0xd0];
static U32 generation[poolSize]{};
static markers::Pool pool{reinterpret_cast<Addr>(records),80,64,0,0,0,0,reinterpret_cast<Addr>(generation)};
static U64 kinds[]={0x0c5b4035,1,0x94fdae17,2,0xec032add,3};
static unsigned made{},removed{};
static bool refused{},closed{};
template<class T> static T get(Addr where) {
    T value{};
    std::memcpy(&value,reinterpret_cast<const void*>(where),sizeof(value));
    return value;
}
static void markerSetup() {
    for (Addr off : {markers::poolRef,markers::managerRef,markers::modelsRef})
        CHECK(VirtualAlloc(reinterpret_cast<void*>(image+off),128,MEM_COMMIT,PAGE_READWRITE));
    put(image+markers::poolRef,reinterpret_cast<Addr>(&pool));
    put(image+markers::poolRef+8,true);
    put(image+markers::managerRef,reinterpret_cast<Addr>(&pool));
    put(image+markers::modelsRef,reinterpret_cast<Addr>(&kinds));
    put(image+markers::modelsRef+8,static_cast<unsigned short>(3));
    for (U32 i=0;i<poolSize;++i) generation[i]=0x1000000+i+1;
}
static bool used(U32 i) { return (generation[i]&0xffffffu)==0xffffffu; }
static Addr objectAt(U32 i) { return reinterpret_cast<Addr>(objects[i]); }
static void freeMarker(U32 i) {
    CHECK(used(i));
    generation[i]=((generation[i]>>24)%127+1)<<24;
    put(reinterpret_cast<Addr>(records[i])+0x40,Addr{});
    --pool.used;
}
static U32 allocate(U32 name,Point at,U32 color,Point rot,Point size,float alpha) {
    for (U32 i=0;i<poolSize;++i) {
        if (used(i)) continue;
        ++pool.used;
        Addr obj=objectAt(i);
        put(reinterpret_cast<Addr>(records[i])+0x40,obj);
        put(obj,image+0x6353fc0);
        put(obj+8,name); put(obj+0x10,at); put(obj+0x20,color);
        put(obj+0x30,rot); put(obj+0x40,size); put(obj+0x50,alpha);
        generation[i]|=0xffffffu;
        return (i<<8)|(generation[i]>>24);
    }
    return 0;
}
static U32 makeMarker(Addr object) {
    CHECK(!closed && (object&15)==8);
    CHECK(get<U64>(get<Addr>(object)+16)==0x5beaad65474b79d6ULL);
    const auto name=get<U32>(object+8),color=get<U32>(object+0x28);
    CHECK(name==0xc5b4035 || name==0x94fdae17);
    const auto at=get<Point>(object+0x18), rot=get<Point>(object+0x38), scale=get<Point>(object+0x48);
    const float alpha=get<float>(object+0x58);
    CHECK(color && at.valid() && rot.valid() && scale.valid());
    CHECK(scale.x>0 && scale.y>0 && scale.z>0 && alpha>0 && alpha<=.4201f);
    if (refused) return 0;
    ++made;
    return allocate(name,at,color,rot,scale,alpha);
}
static U32 removeMarker(U32 handle) {
    const U32 i=handle>>8;
    CHECK(!closed && i<poolSize && used(i));
    CHECK((handle&255)==(generation[i]>>24));
    CHECK(get<Point>(objectAt(i)+0x30).pad==markers::tag); // never touch a game marker
    freeMarker(i);
    ++removed;
    return 1;
}
static int countModel(U32 name) {
    int count{};
    for (U32 i=0;i<poolSize;++i) if (used(i) && get<U32>(objectAt(i)+8)==name) ++count;
    return count;
}
static Addr findModel(U32 name) {
    for (U32 i=0;i<poolSize;++i) if (used(i) && get<U32>(objectAt(i)+8)==name) return objectAt(i);
    CHECK(false);
    return 0;
}
static int roadMode{}, roadCalls{};
static int traces{};
static bool tracePending{}, obstacle{}, hitObstacle{};
static bool canopy{};
static bool boarding{},seatEmpty{},shopHidden{},shopDisabled{};
static U32 groupType=3;
static Point shopIcon{};
static constexpr U32 shopKey=0x96111c13;
static Point shopLive{};
// A selected shop can return the GPS pin from its live blip. Model the
// independently authored coordinates in the build's world group table.
static void shopDefinition(Point live) {
    shopLive=live;
    alignas(16) static unsigned char buckets[4*0xd10]{},definition[0x38]{};
    alignas(16) static Point coords[4]{};
    const auto tableAt=image+gps::worldGroups;
    put(tableAt,live.place() ? 4u : 0u);
    put(tableAt+8,reinterpret_cast<Addr>(buckets));
    if (!live.place()) return;
    const auto bucket=reinterpret_cast<Addr>(buckets)+0xd10*((shopKey>>7)&3);
    const Addr row=bucket+16+3*0xd0;
    const Addr def=reinterpret_cast<Addr>(definition);
    put(bucket+3,static_cast<unsigned char>(shopKey&127));
    put(row,shopKey);
    put(row+8,def);
    put(row+0x18,1u);
    put(def,shopKey);
    put(def+0x2c,2u);
    put(def+0x30,reinterpret_cast<Addr>(coords));
    coords[0]=shopIcon;
}
static Point hitPoint{}, boxMin{}, boxMax{};
static bool boxIntersection(Point from,Point to) {
    float enter=0.f,leave=1.f;
    const auto slab=[&](float a,float b,float lo,float hi) {
        if (std::abs(a-b)<.00001f) return a>=lo && a<=hi;
        const float u=(lo-a)/(b-a),v=(hi-a)/(b-a);
        enter=std::max(enter,std::min(u,v));
        leave=std::min(leave,std::max(u,v));
        return enter<=leave;
    };
    if (!slab(from.x,to.x,boxMin.x,boxMax.x) || !slab(from.y,to.y,boxMin.y,boxMax.y) ||
        !slab(from.z,to.z,boxMin.z,boxMax.z)) return false;
    hitPoint=from+(to-from)*enter;
    return true;
}
static U64* dispatch() {
    output = {};
    switch (hash) {
    case id::createMarker: CHECK(supplied==1); output.a=makeMarker(args[0]); break;
    case id::removeMarker: CHECK(supplied==1); output.a=removeMarker(static_cast<U32>(args[0])); break;
    case id::switching: output.a=switching; break;
    case id::fadedIn: output.a=!fading; break;
    case id::gameplay: output.a=playing; break;
    case id::playerPed: output=ped; break;
    case id::entityExists: CHECK(supplied==2); output.a=1; break;
    case id::dead: requireEntity(ped,3); output.a=!alive; break;
    case id::onFoot: requireEntity(ped,2); output.a=walking; break;
    case id::gettingIn: requireEntity(ped,2); output.a=boarding; break;
    case id::vehicle: requireEntity(ped,3); CHECK(!args[2]); if ((seated && !walking) || previousVehicle) output=car; break;
    case id::seat: requireEntity(car,3); CHECK(static_cast<int>(args[2])==-1);
        if (!seatEmpty) output=passenger?other:ped; break;
    case id::model: requireEntity(car,2); output.a=vehicleModel(); break;
    case id::isBoat: case id::isJetSki: case id::isPlane: case id::isHeli:
    case id::isTrain: case id::isBicycle: case id::isQuad: case id::isBike: case id::isCar:
        CHECK(supplied==1 && args[0]==vehicleModel());
        ++classifierCalls;
        output.a=hash==extraKind || (hash==id::isBike && bike) || (hash==id::isCar && automobile);
        break;
    case id::cameraCoords:
        CHECK(!supplied);
        ++cameraLookups;
        output=std::bit_cast<Cells>(cameraPos);
        break;
    case id::inAir: requireEntity(car,2); output.a=airborne; break;
    case id::waterHeight: {
        CHECK(supplied==3 && args[2] && !(args[2]%16));
        const auto from=std::bit_cast<Point>(Cells{args[0],args[1]});
        CHECK(from.valid() && !from.pad);
        if (waterHere) {
            put(args[2],seaLevel);
            output.a=1;
        }
        break;
    }
    case id::waypoint: output.a=hasWaypoint; break;
    case id::pin:
        output=std::bit_cast<Cells>(pin);
        if (movePinDuringRead.place()) { pin=movePinDuringRead; movePinDuringRead={}; }
        break;
    case id::waypointOff:
        CHECK(hash==0xFDF2CBC60573BE17ull && !supplied && hasWaypoint);
        ++pinRemovals;
        if (!deferRemoval) hasWaypoint=false;
        break;
    case id::coords: requireEntity(walking || !seated || seatEmpty ? ped : car,3);
        output=std::bit_cast<Cells>(position); break;
    case id::nearestGroup: {
        CHECK(supplied==4 && !args[3] && args[2]==std::bit_cast<U32>(2.5f));
        const auto centre=std::bit_cast<Point>(Cells{args[0],args[1]});
        CHECK(centre.valid() && !centre.pad);
        if (shopIcon.place() && length(centre-shopIcon)<2.5f) output.a=shopKey;
        break;
    }
    case id::groupPos: CHECK(supplied==1 && args[0]==shopKey);
        output=std::bit_cast<Cells>(shopLive.place()?shopLive:shopIcon); break;
    case id::groupType: CHECK(supplied==1 && args[0]==shopKey); output.a=groupType; break;
    case id::groupEnabled: CHECK(supplied==1 && args[0]==shopKey); output.a=!shopDisabled; break;
    case id::groupHidden: CHECK(supplied==1 && args[0]==shopKey); output.a=shopHidden; break;
    case id::blipExists: CHECK(supplied==1 && args[0]==marker); output.a=blipExists; break;
    case id::attached:
        CHECK(supplied==1 && args[0]==marker);
        if (noAttachmentData) return nullptr;
        output.a=attached;
        break;
    case id::blipCoords: CHECK(!attached && blipExists && supplied==1 && args[0]==marker);
        output=std::bit_cast<Cells>(missionPoint); break;
    case id::speed: requireEntity(car,2); output.a=std::bit_cast<U32>(bike ? 0.f : carSpeed); break;
    case id::color: {
        CHECK(supplied==5);
        U32 color = missingColor ? 0x00ff00 : (args[0]==0x2799c363 ? (bike ? 0x1de1c7 : 0xd354fe) : 0x35a5ff);
        for (int i=0; i<3; ++i) put(args[i+1],(color>>(16-i*8))&255u);
        put(args[4],255u);
        break;
    }
    case id::ground: {
        if (noPinGround) break;
        CHECK(supplied==4 && !(args[2]%16) && !(args[3]%16));
        const auto start=std::bit_cast<Point>(Cells{args[0],args[1]});
        put(args[2],canopy ? (start.z>4.889375f ? 4.889375f : 2.132777f) : floorZ);
        put(args[3],Point{0,0,1});
        output.a=1;
        break;
    }
    case id::probe: {
        CHECK(!tracePending && supplied==8 && args[7]==4);
        const auto ignore=walking || !seated || seatEmpty ? ped : car;
        CHECK((args[4]==17 || args[4]==19) && args[5]==ignore.a && args[6]==ignore.b);
        const auto src=std::bit_cast<Point>(Cells{args[0],args[1]});
        const auto dst=std::bit_cast<Point>(Cells{args[2],args[3]});
        CHECK(src.valid() && dst.valid() && src.pad==0 && dst.pad==0);
        hitObstacle=obstacle && boxIntersection(src,dst);
        tracePending=true;
        output.a=713;
        ++traces;
        break;
    }
    case id::probeResult:
        CHECK(tracePending && supplied==6 && args[0]==713 && args[5]==1);
        for (int i=1;i<=4;++i) CHECK(args[i] && !(args[i]%16));
        put(args[1],U32(hitObstacle));
        put(args[2],hitPoint);
        tracePending=false;
        output.a=2;
        break;
    case id::road: {
        CHECK(supplied==4 && !args[2] && !args[3]);
        const auto p=std::bit_cast<Point>(Cells{args[0],args[1]});
        ++roadCalls;
        const float across=p.x*static_cast<float>(roadMode);
        output.a=roadMode && ((across>=-14 && across<=6) || (p.y>=24 && p.y<=48));
        break;
    }
    case screenNative: {
        CHECK(supplied==4);
        ++projected;
        Point p = std::bit_cast<Point>(Cells{args[0],args[1]})-position;
        CHECK(p.valid() && p.pad==0);
        if (facingEast) p={-p.y,p.x,p.z};
        if (p.y+5.f<=0 || cameraAway || (topHidden && p.z>2) || (groundBelowFrame && p.z<.5f)) break;
        float focal = 1.04f/(p.y+5.f);
        put(args[2],.5f+p.x*focal*9/16);
        put(args[3],.43f-(p.z-3.1f)*focal);
        output.a=1;
        break;
    }
    default: CHECK(false);
    }
    return &output.a;
}
static void* parent{};
static void* child{};
static void (*script)(){};
static DWORD delay{};
static void WINAPI runScript(void*) { script(); }
static void setup(Hook& api) {
    api.reg = [](HMODULE,void(*main)()){ script=main; };
    api.unreg = [](HMODULE){ script=nullptr; };
    api.log = [](const char* msg){ logText.append(msg).append("\n"); };
    api.wait = [](DWORD ms){ delay=ms; SwitchToFiber(parent); };
    api.build = [](){ return version; };
    api.image = [](){ return reinterpret_cast<void*>(image); };
    api.exists = [](U64 native)->BOOL { return native!=unavailable; };
    api.inView = []()->BOOL { return front; };
    api.begin = [](U64 native){ hash=native; supplied=0; };
    api.push = [](U64 value){ if (supplied>=8) CHECK(false); args[supplied++]=value; };
    api.call = dispatch;
}
static size_t frame() {
    projected=0;
    SwitchToFiber(child);
    return pool.used;
}
// Reconstruct the native's transformed +Z axis. A passing test has to
// prove the direction of the arrowhead, independent of stored angles.
static Point arrowTip(Point r) {
    CHECK(r.x==0);
    return {std::sin(r.y)*std::cos(r.z), std::sin(r.y)*std::sin(r.z),std::cos(r.y)};
}
static void uTurnGeometry() {
    // Two live kind-6 GPS samples relative to the beginning of each U-turn.
    // Rotate and mirror both so the tests also catch a reversed model basis.
    const Point paths[][8]={
        {{-26.115f,-1.045f,1.11f},{-13.861f,-.577f,.48f},{0,0,0},{7.354f,5.251f,-.357f},
         {1.208f,10.813f,-.314f},{-9.169f,10.38f,.036f},{-19.381f,10.09f,.46f},{-31.62f,9.677f,1.154f}},
        {{7.996f,22.709f,.724f},{3.28f,9.099f,.244f},{0,0,0},{-18.781f,-11.49f,.25f},
         {-34.3f,3.118f,.158f},{-34.269f,12.781f,.179f},{-34.269f,22.469f,.149f},{-34.269f,30.969f,.129f}},
        {{0,-26,0},{0,-13,0},{0,0,0},{-2,2,0},{-4,0,0},{-4,-10,0},{-4,-20,0},{-4,-30,0}}
    };
    for (int k=0;k<3;++k) for (float flip : {1.f,-1.f}) for (int j=0;j<12;++j) {
        Route route{};
        const float yaw=static_cast<float>(j)*std::numbers::pi_v<float>/6;
        const float side=k==1 ? flip : -flip;
        for (auto v:paths[k]) {
            v.x*=flip;
            route.points[route.count++]={v.x*std::cos(yaw)-v.y*std::sin(yaw),
                v.x*std::sin(yaw)+v.y*std::cos(yaw),v.z+2};
        }
        route.directions={Direction{2,2,6,side>0 ? 1u : 2u},{7,1,7,0}};
        route.directionCount=2;
        CHECK(route.measure());
        const auto plan=route.plan(route.points[0],0,route.points[7],1,{});
        const auto& t=plan.turn;
        CHECK(t.uTurn() && !plan.second.side && t.span>0.f && t.side==side);
        const auto roads=k==1 ? markers::RoadEdges{5.5f,4,4} : markers::RoadEdges{2.5f,2.5f,2};
        const auto arc=markers::follow(route,t,roads);
        CHECK(arc.uTurn && !arc.ramp && arc.count>=5 && arc.count<=markers::signs);
        const auto layout=markers::arrange(plan,route.points[0],arc);
        const auto across=horizontal(route.points[4]-t.pivot);
        const auto lane=t.approach.right()*side;
        const auto& first=arc.edge[0];
        const auto& last=arc.edge[arc.count-1];
        CHECK(dot(first.position-t.pivot,across)<0 && dot(last.position-route.points[4],across)>0);
        CHECK(dot(first.forward,t.approach)>.6f && dot(last.forward,t.approach)<-.6f);
        CHECK(arrowTip(layout[1].rotation).z>.5f && arrowTip(layout[arc.count].rotation).z<-.5f);
        const auto& crown=arc.edge[arc.count/2];
        CHECK(crown.position.z>first.position.z+.8f && crown.position.z>last.position.z+.8f);
        CHECK(dot(crown.position-t.pivot,t.approach)>dot(route.points[3]-t.pivot,t.approach));
        Point previous{};
        for (int i=0;i<arc.count;++i) {
            const auto& e=arc.edge[i];
            const auto tip=arrowTip(layout[i+1].rotation);
            CHECK(layout[i+1].name==markers::arrow && dot(tip,lane)>0.f);
            CHECK(dot(horizontal(tip),e.forward)>.999f && e.position.valid());
            const auto view=Point{dot(e.position,lane),0,e.position.z-5.1f}*
                (26.f/(26.f+dot(e.position,t.approach)));
            if (i) {
                CHECK(dot(e.position-arc.edge[i-1].position,across)>.25f);
                CHECK(length(e.position-arc.edge[i-1].position)>.9f*e.size);
                CHECK(length(view-previous)>.50f*e.size);
                CHECK(e.tilt<arc.edge[i-1].tilt);
            }
            previous=view;
        }
    }
    // Live left turn trimmed down to just the apex and the return lane.
    Route shortRoute{};
    shortRoute.points={Point{0,0,0},{8.494f,-4.614f,-.14f},{14.652f,-4.458f,-.183f},
        {20.461f,-4.081f,-.28f},{27.561f,1.01f,-.267f}};
    shortRoute.count=5;
    shortRoute.directions={Direction{0,1,6,2}};
    shortRoute.directionCount=1;
    CHECK(shortRoute.measure());
    const auto turn=shortRoute.next(0,100);
    CHECK(turn.uTurn() && turn.approach.x<-.99f);
    const auto arc=markers::follow(shortRoute,turn);
    CHECK(arc.uTurn && arc.edge[0].position.y>3.f && arc.edge[arc.count-1].position.y<-4.f);
    std::puts("U-turns: 11 m and 34 m GPS samples, 4 m street, mirrored rotations and partial instruction passed.");
}
static void broadCorner() {
    // Measured with a motorcycle on approach to the reported left turn.
    // Origin translated to the first route node. Also test mirrored and
    // rotated junctions so north-facing intersections cannot mask a yaw bug.
    const Point local[]={{0,0,0},{-7.61f,7.19f,-.03f},{-10.96f,10.45f,0},
        {-14.31f,13.71f,.03f},{-31.22f,22.08f,.12f},{-47.68f,12.76f,.01f},
        {-50.12f,10.23f,.01f},{-52.58f,7.69f,.02f},{-58.5f,1.69f,.1f},
        {-64.53f,-4.2f,.08f},{-70.4f,-9.75f,-.17f}};
    bool print=true;
    for (float sign : {-1.f,1.f}) for (int angle=0;angle<12;++angle) {
        const float yaw=angle*std::numbers::pi_v<float>/6;
        Route route{};
        for (auto v:local) {
            v.x*=-sign;
            route.points[route.count++]={v.x*std::cos(yaw)-v.y*std::sin(yaw),
                v.x*std::sin(yaw)+v.y*std::cos(yaw),2+v.z};
        }
        route.directionCount=2;
        route.directions[0]={3,2,5,sign<0 ? 2u:1u};
        route.directions[1]={10,1,7,0};
        CHECK(route.measure());
        const auto start=route.sample(route.at[3]-15.24f);
        const auto target=route.points[10];
        const auto plan=route.plan(start,0,target,gps::waypointColor,{});
        const auto& t=plan.turn;
        CHECK(t.side==sign && nearValue(t.ahead,15.24f) && t.span>37 && t.span<39);
        const auto curve=markers::follow(route,t);
        CHECK(curve.count>=12 && curve.count<=markers::signs);
        const auto exit=horizontal(route.points[8]-route.points[5]);
        const auto lateral=t.approach.right()*sign;
        const auto& first=curve.edge[0];
        const auto& last=curve.edge[curve.count-1];
        CHECK(dot(last.forward,exit)>.97f);
        CHECK(dot(first.forward,last.forward)<.9f);
        CHECK(length(last.position-first.position)>32);
        const auto line=horizontal(last.position-first.position);
        const float sag=std::abs(dot(curve.edge[curve.count/2].position-first.position,line.right()));
        CHECK(sag>6);
        const auto layout=markers::arrange(plan,start,curve);
        for (int i=0;i<curve.count;++i) {
            const auto& e=curve.edge[i];
            if (i) {
                const auto& prev=curve.edge[i-1];
                const float space=length(e.position-prev.position);
                CHECK(space>2.5f && space<3.6f && e.s>prev.s);
                CHECK(dot(e.forward,prev.forward)>.93f);
            }
            const auto tangent=horizontal(route.sample(e.s+12)-route.sample(e.s-12));
            CHECK(dot(e.position-route.sample(e.s),tangent.right()*sign)<-1.3f);
            CHECK(layout[i+1].name==markers::arrow);
            const auto direction=arrowTip(layout[i+1].rotation);
            CHECK(nearValue(direction.z,0) && dot(direction,lateral)>.59f);
            CHECK(dot(direction,e.forward)>.999f);
        }
        const auto inside=route.plan(route.points[4],0,target,1,{});
        CHECK(inside.turn.side==sign && inside.turnAlpha>.41f);
        CHECK(!route.plan(route.points[5],0,target,1,{}).turnAlpha);
        if (print) {
            std::printf("50 ft left, GPS %.2f m: %d chevrons, %.2f m curve depth.\n",t.span,curve.count,sag);
            print=false;
        }
    }
    position={0,0,1};
}
static void fullStreet(Hook& api) {
    for (int side : {-1,1}) {
        roadMode=side;
        const float sign=static_cast<float>(side);
        Route route{};
        route.points={Point{0,0,1},{0,18,1},{sign*6,32,1},{sign*18,36,1},{sign*80,36,1}};
        route.count=5;
        route.directionCount=1;
        route.directions[0]={1,2,2,side>0 ? 1u:2u};
        CHECK(route.measure());
        const auto turn=route.next(18.f-5.4864f,100);
        markers::Survey survey{};
        const auto edges=survey.measure(api,route,turn,20);
        CHECK(edges.outside>=14 && edges.outside<=14.3f && edges.inside>=6 && edges.inside<=6.3f);
        CHECK(edges.departure>=12 && edges.departure<=12.3f);
        const int probes=roadCalls;
        survey.measure(api,route,turn,120);
        CHECK(probes==roadCalls);
        const auto bend=markers::follow(route,turn,edges);
        CHECK(bend.count>12);
        CHECK(bend.edge[0].position.x*sign<-13.5f);
        CHECK(bend.edge[bend.count-1].position.x*sign>6);
        CHECK(bend.edge[bend.count-1].position.y>47.5f);
        for (int i=0;i<bend.count;++i) {
            const auto& e=bend.edge[i];
            CHECK(e.forward.x*sign>.6f && e.position.z>2);
            if (i) CHECK(length(e.position-bend.edge[i-1].position)>2.4f);
        }
        std::printf("18 ft approach, %d markers across 20 m road, edge %.2f m.\n",bend.count,edges.outside);
    }
    roadMode=0;
    for (float distance : {12.f,200.f,500.f,1000.f,2000.f,4200.f}) {
        Guide plan{{0,distance,1},{},.42f,0,gps::waypointColor};
        const auto layout=markers::arrange(plan,position,{});
        CHECK(layout[0].name==markers::cylinder && !layout[1].name);
        const auto size=layout[0].scale;
        CHECK(size.x==size.y && size.z==4000.f && size.x<=576);
        if (distance>=200) CHECK(size.x>9);
        std::printf("Distance %.0f m: diameter %.2f m, height %.1f m.\n",distance,size.x,size.z);
    }
}
static void lanesAndAlleys(Hook& api) {
    for (int direction : {-1,1}) {
        const float side=static_cast<float>(direction);
        const U32 flag=direction>0 ? 1u : 2u;
        Route r{};
        r.points={Point{0,0,1},{0,20,1},{side*2,36,1},{side*5,50,1},{side*20,110,1},{side*31,165,1}};
        r.count=6;
        r.directions={Direction{1,2,3,flag},{5,1,7,0}};
        r.directionCount=2;
        CHECK(r.measure());
        const auto turn=r.next(0,200);
        CHECK(turn.side==side && !turn.joined);
        for (auto edges : {markers::RoadEdges{14,6,2.25f},markers::RoadEdges{10,2.25f,1.75f}}) {
            const auto b=markers::follow(r,turn,edges);
            CHECK(b.ramp && !b.tight && b.count>=5);
            CHECK(b.edge[0].position.x*side<1.f-edges.outside);
            CHECK(b.edge[b.count-1].position.x*side>edges.inside-1.f);
            for (int i=0;i<b.count;++i) {
                CHECK(b.edge[i].forward.x*side>.60f);
                if (i) {
                    CHECK((b.edge[i].position.x-b.edge[i-1].position.x)*side>1.3f);
                    CHECK(length(b.edge[i].position-b.edge[i-1].position)<3.15f);
                }
            }
        }
        // Keep + turn mark one fork. The next distinct instruction must
        // still be previewed, including after GPS trims the keep segment.
        r.points={Point{0,0,1},{0,20,1},{side*2,36,1},{side*5,47,1},{side*10,60,1},
                  {side*23,66,1},{side*90,66,1},{side*90,150,1}};
        r.count=8;
        r.directions={Direction{1,1,3,flag},{3,2,2,flag},{6,0,2,3u-flag},{7,0,7,0}};
        r.directionCount=4;
        CHECK(r.measure());
        auto plan=r.plan(r.points[0],30,r.points[7],1,{});
        CHECK(plan.turn.joined && nearValue(plan.turn.start+plan.turn.span,r.at[5]));
        CHECK(plan.second.start==r.at[6] && plan.second.side==-side);
        Row row{};
        CHECK(row.update(api,r,plan.turn,plan.turnAlpha,10,true,1.f)>0);
        const auto trimmed=r.plan(r.points[2],30,r.points[7],1,{});
        CHECK(trimmed.turn.start==r.at[3] && row.tracks(r,trimmed.turn));
        r.directionCount=2;
        plan=r.plan(r.points[0],30,r.points[7],1,{});
        CHECK(plan.turn.joined && !plan.second.side);
        // Two real corners in the same direction around a small block.
        r.points={Point{0,0,1},{0,20,1},{side*10,30,1},{side*21,30,1},{side*31,20,1},{side*31,-60,1}};
        r.count=6;
        r.directions={Direction{1,1,2,flag},{3,1,2,flag},{5,0,7,0}};
        r.directionCount=3;
        CHECK(r.measure());
        plan=r.plan(r.points[0],30,r.points[5],1,{});
        CHECK(!plan.turn.joined && plan.second.side==side && plan.second.start==r.at[3]);
    }
    std::puts("Mirrored exits spanning 12.25 and 20 m, single fork row, preview and distinct consecutive turns passed.");

    // Recorded GPS, translated to a local origin. Road edges were absent.
    Route alley{};
    alley.points={Point{0,0,1},{-7.82f,2.97f,1.09f},{-12.28f,3,1.16f},{-16.62f,3.03f,1.2f},
        {-21.62f,2.87f,1.38f},{-26.62f,2.78f,1.7f},{-31.62f,2.84f,2.01f},{-36.62f,3,2.19f},
        {-40.96f,2.94f,2.23f},{-45.31f,2.97f,2.19f},{-51.27f,4.38f,2.1f},
        {-53.5f,9.9f,1.99f},{-53.43f,16.62f,1.90f}};
    alley.count=13;
    alley.directionCount=3;
    alley.directions={Direction{0,1,2,2},{9,2,2,1},{12,1,7,0}};
    CHECK(alley.measure());
    const auto plan=alley.plan(alley.points[0],0,alley.points[12],1,{});
    CHECK(plan.turn.side==-1 && plan.second.side==1);
    auto entrance=markers::follow(alley,plan.turn);
    CHECK(entrance.tight && entrance.count>=2 && entrance.count<8);
    const auto original=markers::follow(alley,plan.second);
    CHECK(original.tight && original.count>=4 && original.count<10);
    auto bend=original;
    int budget=12;
    markers::fit(bend,api,{0,250,1},car,budget);
    CHECK(!bend.checked && budget==12);
    // At 100 m no props have streamed in. The normal pass must not
    // permanently accept these positions when the yard loads later.
    for (int tick=0;tick<10 && bend.checked<bend.count;++tick) {
        budget=12;
        markers::fit(bend,api,alley.points[8]+Point{0,100,0},car,budget);
    }
    CHECK(bend.checked==bend.count && !bend.adjusted && !bend.closePass);
    const auto fit=[&] {
        for (int tick=0;tick<10 && (!bend.closePass || bend.checked<bend.count);++tick) {
            const auto before=traces;
            budget=12;
            markers::fit(bend,api,alley.points[8],car,budget);
            CHECK(budget>=0 && traces-before==12-budget && !tracePending);
        }
        CHECK(bend.checked==bend.count && bend.closePass && bend.adjusted>0 && bend.adjusted<=bend.count);
        const auto before=traces;
        budget=12;
        markers::fit(bend,api,alley.points[8],car,budget);
        CHECK(before==traces);
    };
    obstacle=true;
    boxMin={-65,-4,2.5f};
    boxMax={-43,1.75f,6};
    fit();
    int visible=0,shifted=0;
    for (int i=0;i<bend.count;++i) {
        const auto& e=bend.edge[i];
        if (!e.size) continue;
        CHECK(e.size<2.f);
        ++visible;
        if (length(e.position-original.edge[i].position)>.02f) ++shifted;
        const Point half=e.forward*(.36f*e.size+.16f);
        CHECK(!boxIntersection(e.position-half,e.position+half));
    }
    CHECK(visible>=3 && shifted>0);
    std::printf("Recorded alley, %d signs at entry and %d at exit, %d set back from simulated trailer.\n",
                entrance.count,visible,shifted);
    bend=original;
    const int blocked=bend.count/2;
    boxMin=bend.edge[blocked].road-Point{1,1,4};
    boxMax=bend.edge[blocked].road+Point{1,1,4};
    fit();
    CHECK(!bend.edge[blocked].size);
    const auto layout=markers::arrange(plan,alley.points[0],entrance,bend);
    CHECK(!layout[1+markers::signs+blocked].name && layout[1+markers::signs].name);
    // The top corner clips a narrow projecting beam, above the centre ray.
    bend=original;
    const auto& edge=bend.edge[blocked];
    const Point beam=edge.position+edge.forward*.39f+Point{0,0,.38f*edge.size};
    boxMin=beam-Point{.10f,.10f,.08f};
    boxMax=beam+Point{.10f,.10f,.08f};
    fit();
    CHECK(!bend.edge[blocked].size);
    obstacle=false;
    const auto shortened=alley.plan(alley.points[8],0,alley.points[12],1,{});
    CHECK(shortened.turn.side==1 && !shortened.second.side);
    // The full runtime should keep the corrected preview in place after
    // the game drops the first 8 GPS points and promotes the second turn.
    Runtime app{};
    app.hook=api;
    app.gps.base=image;
    const Point saved=pin;
    position=alley.points[0];
    pin=alley.points[12];
    bike=true;
    const auto row=setRoute(0);
    std::memcpy(reinterpret_cast<void*>(row+gps::nodes),alley.points.data(),13*sizeof(Point));
    put(row+gps::size,13);
    put(row+gps::instructions,reinterpret_cast<Addr>(alley.directions.data()));
    put(row+gps::instructionCount,3);
    obstacle=true;
    boxMin={-65,-4,2.5f};
    boxMax={-43,1.75f,6};
    for (U64 now=100;now<=1000;now+=33) CHECK(app.step(now)==0);
    CHECK(app.second.bend.adjusted>0 && app.second.bend.closePass);
    const auto preview=app.second.bend;
    position=alley.points[8];
    std::memcpy(reinterpret_cast<void*>(row+gps::nodes),alley.points.data()+8,5*sizeof(Point));
    const Direction trimmed[]={{1,2,2,1},{4,1,7,0}};
    put(row+gps::instructions,reinterpret_cast<Addr>(trimmed));
    put(row+gps::instructionCount,2);
    put(row+gps::size,5);
    for (U64 now=1100;now<=1900;now+=33) CHECK(app.step(now)==0);
    CHECK(app.first.bend.count==preview.count && !app.second.bend.count);
    CHECK(countModel(markers::arrow)==visible);
    for (int i=0;i<preview.count;++i) {
        const auto& expected=preview.edge[i];
        CHECK(length(app.first.bend.edge[i].position-expected.position)<.001f);
        CHECK(app.first.bend.edge[i].size==expected.size);
        if (expected.size) CHECK(length(app.scene.items[i+1].model.position-expected.position)<.001f);
    }
    CHECK(!app.clear(0) && !pool.used && made==removed);
    position={0,0,1};
    pin=saved;
    bike=obstacle=false;
    setRoute(0);
    std::puts("Corrected alley row retained through 13-to-5 point GPS handoff.");
}
static float approachFactor(Point p) {
    const float d=std::hypot(p.x-position.x,p.y-position.y);
    return fade(5.f,20.f,d);
}
static void arrowApproach(Hook& api) {
    // The fitted positions, not the GPS samples, determine visibility on both rows.
    markers::Bend bend{};
    bend.count=4;
    bend.edge[0].position={3,4,3};
    bend.edge[1].position={-12.5f,0,2};
    bend.edge[2].position={0,20,2};
    bend.edge[3].position={0,24,2};
    Guide guide{};
    guide.turn.side=1;
    guide.second.side=-1;
    guide.turnAlpha=.42f;
    guide.secondAlpha=.273f;
    const auto layout=markers::arrange(guide,{0,0,1},bend,bend);
    for (int i : {1,1+markers::signs}) {
        const float base=i==1 ? .42f : .273f;
        CHECK(!layout[i].name);
        CHECK(nearValue(layout[i+1].opacity,.5f*base));
        CHECK(nearValue(layout[i+2].opacity,base));
        CHECK(nearValue(layout[i+3].opacity,.72f*base));
    }

    Runtime app{};
    app.hook=api;
    app.gps.base=image;
    const auto row=setRoute(0);
    const auto saved=pin;
    pin={84,46,1};
    position={0,0,1};
    carSpeed=50.f;
    for (U64 t=0;t<=1000;t+=50) CHECK(!app.step(t));
    const auto& item=app.scene.items[2];
    CHECK(item.id && nearValue(item.model.opacity,.42f));
    const auto p=item.model.position;
    float previous=item.model.opacity;
    // 0.5 m per 10 ms = 180 km/h. The GPS buffer empties in mid-approach.
    for (int k=0;k<=32;++k) {
        const float distance=20.f-static_cast<float>(k)*.5f;
        position={p.x,p.y-distance,1};
        if (k==16) put(row+gps::size,0);
        CHECK(!app.step(1100+10*k));
        CHECK(countModel(markers::cylinder)==1 && app.first.bend.count==6);
        if (distance<=5.f) {
            CHECK(!item.id && countModel(markers::arrow)>0);
            continue;
        }
        CHECK(item.id);
        const float actual=get<float>(objectAt(item.id>>8)+0x50);
        CHECK(actual>0 && actual<=previous && previous-actual<.022f);
        CHECK(std::abs(actual-.42f*fade(5.f,20.f,distance))<.0011f);
        if (k==15) CHECK(nearValue(actual,.21f));
        previous=actual;
    }
    CHECK(!app.clear(0) && !pool.used && made==removed);
    position={0,0,1};
    pin=saved;
    carSpeed=15;
    setRoute(0);
    std::puts("Arrow fade: both rows, 20/12.5/5 m, 180 km/h and GPS interruption passed.");
}
static void previewTransition(Hook& api) {
    Runtime app{};
    app.hook=api;
    app.gps.base=image;
    const Point saved=pin;
    const auto row=setRoute(0);
    const Point path[]={{0,0,1},{0,100,1},{35,100,1},{35,275,1}};
    const Direction steps[]={{1,0,3,1},{2,0,3,2},{3,0,7,0}};
    put(row+gps::nodes,path);
    put(row+gps::size,4);
    put(row+gps::instructions,reinterpret_cast<Addr>(steps));
    pin=path[3];
    carSpeed=30;
    cameraAway=true;
    projected=0;
    const auto& main=app.scene.items[3];
    const auto& preview=app.scene.items[3+markers::signs];
    float previous=0;
    for (U64 now=1000;now<=1700;now+=50) {
        CHECK(app.step(now)==0 && countModel(markers::arrow)==12);
        CHECK(countModel(markers::cylinder)==1 && projected==0);
        CHECK(main.id && preview.id && main.model.rotation.y>0 && preview.model.rotation.y<0);
        const float alpha=get<float>(objectAt(main.id>>8)+0x50);
        CHECK(alpha>=previous && alpha-previous<.07f);
        if (now==1000) CHECK(alpha>0 && alpha<.02f);
        if (now==1250) CHECK(alpha>.12f && alpha<.25f);
        previous=alpha;
    }
    CHECK(previous>.40f && preview.model.opacity>.25f && preview.model.opacity<.28f);
    const auto settled=made;
    const auto fixed=app.scene.items;
    for (U64 i=1;i<=8;++i) {
        cameraAway=!(i%2);
        CHECK(app.step(1700+i*10)==0 && projected==0 && made==settled);
        for (int j=0;j<markers::limit;++j) {
            CHECK(app.scene.items[j].id==fixed[j].id);
            CHECK(app.scene.items[j].model.opacity==fixed[j].model.opacity);
        }
    }
    cameraAway=false;
    std::printf("Off-camera fade completed for both turns. Eight camera reversals kept all 13 native handles.\n");
    carSpeed=0;
    CHECK(app.step(1800)==0 && app.previewSpeed>29 && made==settled);
    const auto dim=preview.model.opacity;
    const auto start=preview.born;
    const auto closeToFirst=[&](U64 now) {
        CHECK(app.step(now)==0);
        int visible=0;
        for (int i=1;i<=6;++i) {
            const auto& item=app.scene.items[i];
            const float factor=approachFactor(fixed[i].model.position);
            CHECK(bool(item.id)==(factor>0));
            if (item.id) {
                ++visible;
                CHECK(item.model.opacity<=fixed[i].model.opacity*factor+.001f);
            }
            CHECK(app.scene.items[i+markers::signs].id==fixed[i+markers::signs].id);
        }
        CHECK(countModel(markers::arrow)==visible+6);
    };
    position={0,99,1};
    facingEast=true;
    closeToFirst(1850);
    position={3,100,1};
    closeToFirst(1900);
    CHECK(app.first.last.side>0 && preview.born==start && preview.model.opacity==dim);
    position={15,100,1};
    CHECK(app.step(1950)==0 && countModel(markers::arrow)==6);
    CHECK(main.born==start && main.model.opacity>=dim && main.model.opacity<dim+.07f);
    CHECK(main.model.rotation.y<0 && !preview.id);
    for (U64 now=2000;now<=2200;now+=50) CHECK(app.step(now)==0);
    CHECK(main.model.opacity>.40f && app.step(15000)==0 && !app.previewSpeed);
    CHECK(app.clear(0)==0 && !pool.used && made==removed);
    // Resizing must apply just once and keep the base level. A single-row
    // setup must not create a preview when GPS advances before the exit.
    facingEast=false;
    position=path[0];
    app.settings.arrowSize=.75f;
    app.settings.secondTurn=false;
    app.settings.beaconWidth=.5f;
    app.settings.beaconOpacity=.4f;
    CHECK(app.step(16000)==0 && main.id && !preview.id);
    CHECK(nearValue(main.model.scale.x,fixed[3].model.scale.x*.75f));
    CHECK(nearValue(main.model.position.z-.5f*main.model.scale.x,
                    fixed[3].model.position.z-.5f*fixed[3].model.scale.x));
    CHECK(nearValue(app.scene.items[0].model.scale.x,fixed[0].model.scale.x*.5f));
    CHECK(nearValue(app.scene.items[0].model.opacity,.42f*.4f));
    CHECK(app.step(16700)==0 && nearValue(main.model.scale.x,fixed[3].model.scale.x*.75f));
    facingEast=true;
    position={3,100,1};
    CHECK(!app.step(16800) && app.first.last.side>0 && !app.plan.second.side && !app.second.opacity);
    position={15,100,1};
    CHECK(!app.step(16900) && main.id && main.model.rotation.y<0 && !preview.id);
    CHECK(!app.clear(0) && !pool.used && made==removed);
    facingEast=false;
    position=path[0];
    pin=saved;
    carSpeed=15;
    setRoute(0);
    std::printf("Two visible rows, 550 ms fade, braking, preview handoff and removal passed.\n");
}
static void movingCorner(Hook& api) {
    const Point saved=pin;
    for (int side : {-1,1}) {
        const float sign=static_cast<float>(side);
        const Point path[]={{0,0,1},{0,18,1},{sign*6,32,1},{sign*18,36,1},
                            {sign*35,36,1},{sign*80,36,1}};
        const auto row=setRoute(0);
        Direction steps[2]{};
        // The game removes driven nodes. The first instruction loses
        // its start index, then its span, then disappears entirely.
        const auto trim=[&](U32 skip) {
            std::memcpy(reinterpret_cast<void*>(row+gps::nodes),path+skip,(6-skip)*sizeof(Point));
            put(row+gps::size,6-skip);
            steps[0]={skip ? 0u : 1u,skip ? 3u-skip : 2u,2,side>0 ? 1u : 2u};
            steps[1]={5u-skip,0,7,0};
            put(row+gps::instructions,reinterpret_cast<Addr>(steps+(skip==3 ? 1 : 0)));
            put(row+gps::instructionCount,skip==3 ? 1 : 2);
        };
        Runtime app{};
        app.hook=api;
        app.gps.base=image;
        bike=side<0;
        roadMode=side;
        position=path[0];
        pin=path[5];
        trim(0);
        for (U64 now=100;now<=900;now+=50) CHECK(app.step(now)==0);
        const auto fixed=app.scene.items;
        const int n=app.first.bend.count;
        CHECK(n==17 && countModel(markers::arrow)==n);
        const int before=roadCalls;
        const auto stable=[&](U64 now) {
            const auto previous=app.scene.items;
            CHECK(app.step(now)==0);
            CHECK(roadCalls==before);
            int visible=0;
            for (int i=1;i<=n;++i) {
                const auto& item=app.scene.items[i];
                const float factor=approachFactor(fixed[i].model.position);
                CHECK(bool(item.id)==(factor>0));
                if (!item.id) continue;
                ++visible;
                const float maxAlpha=(i==1 || i==n ? .72f : 1.f)*.42f*factor;
                CHECK(item.model.opacity>0 && item.model.opacity<=maxAlpha+.001f);
                if (previous[i].id && previous[i].model.opacity>=maxAlpha-.001f) {
                    CHECK(std::abs(item.model.opacity-maxAlpha)<.0011f);
                    if (nearValue(previous[i].model.opacity,maxAlpha)) CHECK(item.id==previous[i].id);
                }
                const Addr obj=objectAt(item.id>>8);
                CHECK(length(get<Point>(obj+0x10)-fixed[i].model.position)==0);
                CHECK(length(get<Point>(obj+0x30)-fixed[i].model.rotation)==0);
            }
            CHECK(countModel(markers::arrow)==visible);
        };
        roadMode=0;
        position={1,14,1};
        put(row+gps::nodes,Point{1,12,1});
        stable(1000);
        put(row+gps::instructionCount,0); // same road, temporarily only GPS nodes
        stable(1080);
        trim(1);
        position=path[1];
        stable(1120);
        cameraAway=true;
        put(row+gps::size,0);
        stable(1220);
        trim(2);
        position=path[2];
        stable(1350);
        cameraAway=false;
        trim(3);
        stable(1500);
        for (U64 now=1550;now<=2200;now+=50) stable(now);
        const auto stopped=made;
        stable(12000); // stopped inside the intersection after GPS handoff
        CHECK(made==stopped);
        position=path[3];
        stable(12500);
        position={22*sign,36,1};
        CHECK(app.step(13000)==0 && countModel(markers::arrow)==n);
        CHECK(app.scene.items[3].model.opacity<fixed[3].model.opacity);
        position={26*sign,36,1};
        CHECK(app.step(13500)==0 && !countModel(markers::arrow));
        CHECK(!app.clear(0) && !pool.used && made==removed);
        bike=false;
    }
    position={0,0,1};
    pin=saved;
    setRoute(0);
    std::printf("Left/right, 17 fixed positions each. Proximity, GPS trimming, camera pan, 10 s stop, exit fade passed.\n");
}
static void rerouting(Hook& api) {
    const Point saved=pin;
    Runtime app{};
    app.hook=api;
    app.gps.base=image;
    const auto row=setRoute(0);
    pin={100,250,1};
    carSpeed=35.f;
    const Point distant[]={{0,0,1},{0,260,1},{100,260,1}};
    put(row+gps::nodes,distant);
    cameraAway=true;
    CHECK(!app.step(1000) && countModel(markers::arrow)==6 && countModel(markers::cylinder)==1);
    cameraAway=false;
    CHECK(!app.step(1100) && countModel(markers::arrow)==6);
    carSpeed=0;
    CHECK(!app.step(17000) && !app.previewSpeed && countModel(markers::arrow)==6);
    position={0,254,1};
    CHECK(!app.step(17100) && countModel(markers::arrow)==6);
    // Rerouting at the same intersection and same destination must
    // release the wrong side, even inside the physical exit hold area.
    const Point otherRoad[]={{0,230,1},{0,260,1},{-80,260,1}};
    const Direction left[]={{1,0,2,2},{2,0,7,0}};
    put(row+gps::nodes,otherRoad);
    put(row+gps::instructions,reinterpret_cast<Addr>(left));
    put(row+gps::instructionCount,2);
    position={0,247,1};
    CHECK(!app.step(17200) && countModel(markers::arrow)==6);
    CHECK(app.first.last.side==-1 && !app.second.opacity);
    put(row+gps::size,0);
    CHECK(!app.step(17300) && countModel(markers::arrow)==6);
    CHECK(!app.step(17600) && !countModel(markers::arrow));
    put(row+gps::size,3);
    CHECK(!app.step(17700) && countModel(markers::arrow)==6);
    pin={-95,285,1};
    put(row+gps::size,0);
    CHECK(!app.step(17800) && !countModel(markers::arrow));
    CHECK(!app.clear(0) && !pool.used && made==removed);
    carSpeed=15;
    position={0,0,1};
    pin=saved;
    setRoute(0);
    std::printf("Braking, change of road, GPS loss timeout and target replacement passed.\n");
}
static void beaconApproach(Hook& api,float kmh,U64 tick,bool onFoot) {
    Runtime app{};
    app.hook=api;
    app.gps.base=image;
    const Point saved=pin;
    const Point origin=position;
    const auto row=setRoute(0);
    put(row+gps::size,0);
    walking=onFoot;
    pin={0,200,.7f};
    carSpeed=kmh/3.6f;
    const float step=carSpeed*static_cast<float>(tick)*.001f;
    const float start=onFoot ? 35.f : 200.f;
    const float end=onFoot ? 12.f : 20.f;
    const int frames=static_cast<int>(std::ceil((start-end)/step));
    float largestWidth=0,largestHeight=0;
    int updates=0;
    Point last{};
    U64 now=1000;
    for (int i=0;i<=frames;++i,now+=tick) {
        const float distance=std::max(end,start-step*static_cast<float>(i));
        position=pin-Point{0,distance,0};
        CHECK(!app.step(now) && pool.used==1);
        const auto obj=findModel(markers::cylinder);
        const auto size=get<Point>(obj+0x40);
        CHECK(size.x==size.y && size.x>=1.8f && size.z==4000.f);
        CHECK(nearValue(get<Point>(obj+0x10).y,pin.y));
        if (i) {
            CHECK(size.x<=last.x && size.z<=last.z);
            if (size.x!=last.x) ++updates;
            largestWidth=std::max(largestWidth,(last.x-size.x)/last.x);
            largestHeight=std::max(largestHeight,(last.z-size.z)/last.z);
        }
        last=size;
    }
    std::printf("Beacon %.0f to %.0f m at %.1f km/h, %llu ms: %d/%d width updates, largest steps %.3f%% wide, %.3f%% high.\n",
        start,end,kmh,tick,updates,frames,largestWidth*100.f,largestHeight*100.f);
    CHECK(updates>=frames-2);
    CHECK(largestWidth<step*(onFoot ? .27f : .036f)/last.x+.0003f && largestHeight==0.f);
    for (U64 elapsed=0;elapsed<700;elapsed+=tick) CHECK(!app.step(now+elapsed));
    const auto settled=made;
    CHECK(!app.step(now+850) && made==settled);
    position=position-Point{0,2,0};
    CHECK(!app.step(now+883) && pool.used==1);
    CHECK(get<Point>(findModel(markers::cylinder)+0x40).x>last.x-.1f);
    pin={100,500,1};
    CHECK(!app.step(now+916) && pool.used==1);
    CHECK(nearValue(get<Point>(findModel(markers::cylinder)+0x10).x,pin.x));
    CHECK(!app.clear(0) && !pool.used && made==removed);
    position=origin;
    pin=saved;
    carSpeed=15;
    walking=false;
    setRoute(0);
}
static void coveredPin(Hook& api) {
    // Reported shop at 63 ft. The old query accepted the awning 2.757 m
    // above the pin. The last road node is in front of the building.
    const auto saved=pin;
    const Point shop{-755.339294f,654.016479f,2.132777f};
    shopIcon={-755.774658f,654.891724f,3.90f};
    const Point aligned{shopIcon.x,shopIcon.y,shop.z};
    shopDefinition(shop);
    CHECK(length(Gps<>{image}.mapIcon(shopKey)-shopIcon)<.001f);
    CHECK(!Gps<>{image}.mapIcon(shopKey+512u).place());
    put(image+gps::worldGroups,3u);
    CHECK(!api.shopCentre(shop).place());
    shopDefinition(shop);
    CHECK(length(aligned-shop)>.97f && length(aligned-shop)<.99f);
    CHECK(length(api.shopCentre(shop)-aligned)<.001f);
    shopHidden=true;
    CHECK(!api.shopCentre(shop).place());
    shopHidden=false;
    shopDisabled=true;
    CHECK(!api.shopCentre(shop).place());
    shopDisabled=false;
    groupType=2;
    CHECK(!api.shopCentre(shop).place());
    groupType=3;
    CHECK(!api.shopCentre(aligned+Point{1.8f,0,0}).place());
    const Point path[]={{-750.756592f,661.919434f,1.982668f},{-748.425781f,656.351074f,1.981784f},
                        {-752.624268f,656.225464f,1.982424f}};
    const auto row=setRoute(0);
    put(row+gps::nodes,path);
    put(row+gps::instructionCount,0);
    pin=shop;
    position=shop+Point{0,19.2f,0};
    bike=canopy=true;
    Runtime app{};
    app.hook=api;
    app.gps.base=image;
    const auto check=[&](U64 now) {
        const int before=traces;
        CHECK(!app.step(now) && pool.used==1 && countModel(markers::cylinder)==1);
        CHECK(traces-before<=12 && !tracePending);
        const auto obj=findModel(markers::cylinder);
        const auto p=get<Point>(obj+0x10),s=get<Point>(obj+0x40);
        CHECK(p.x==shopIcon.x && p.y==shopIcon.y && nearValue(p.z,shop.z+.015f));
        CHECK(app.target.x==shop.x && app.target.y==shop.y);
        CHECK(s.x>3.f && s.x<3.1f && s.y==s.x && s.z==4000.f);
        CHECK(p.z<4.889375f && p.z+s.z>4.889375f);
    };
    check(1000);
    const auto stable=made;
    const auto probed=traces;
    check(1210);
    walking=true;
    put(row+gps::shown,false);
    check(1500);
    CHECK(made==stable && traces==probed);
    pin.z=0;
    check(1650);
    pin=shop;
    U64 clock=2000;
    const U32 handle=app.scene.items[0].id;
    for (bool motorcycle : {true,false}) {
        bike=motorcycle;
        walking=true;
        put(row+gps::shown,false);
        check(clock);
        walking=seated=false;  // no vehicle and no boarding flag yet
        check(clock+=30);
        boarding=true;
        for (int tick=0;tick<60;++tick) check(clock+=33);
        seated=seatEmpty=true;
        check(clock+=33);
        boarding=false;        // missing driver after the animation
        check(clock+=33);
        seatEmpty=false;
        check(clock+=33);     // seat confirmed before the route
        put(row+gps::shown,true);
        put(row+gps::nodes,std::numeric_limits<float>::infinity());
        check(clock+=80);     // partially written GPS
        put(row+gps::nodes,path);
        check(clock+=80);
        CHECK(app.scene.items[0].id==handle && made==stable && traces==probed);
        CHECK(app.mode==(motorcycle ? Mode::bike : Mode::car));
        clock+=2000;
    }
    walking=true;
    check(clock);
    // Replay the sight lines from 159, 113 and 41 feet. No extra
    // cylinder above the shop, even at the previous split distance.
    for (float distance : {120.f,100.f,80.f,48.4632f,34.4424f,30.f,25.f,18.5f,12.4968f,10.f,7.5f}) {
        position=shop+Point{0,distance,0};
        CHECK(!app.step(clock+=300) && pool.used==1 && countModel(markers::cylinder)==1);
        const auto obj=findModel(markers::cylinder);
        const auto p=get<Point>(obj+0x10),s=get<Point>(obj+0x40);
        CHECK(p.x==shopIcon.x && p.y==shopIcon.y && nearValue(p.z,shop.z+.015f));
        CHECK(s.x==s.y && s.z==4000.f && p.z<4.889375f && p.z+s.z>4.889375f);
        if (distance==34.4424f) CHECK(nearValue(s.x,3.6079264f));
        const float alpha=get<float>(obj+0x50);
        const float factor=distance==120.f ? 1.f : distance==100.f ? .75f : .5f;
        CHECK(nearValue(alpha,.42f*.62f*factor*fade(7.f,30.f,distance)));
        std::printf("Shop at %.2f m, single native cylinder %.2f x %.2f m, alpha %.4f.\n",distance,s.x,s.z,alpha);
    }
    const auto atShop=pinRemovals;
    for (bool approaching : {true,false}) {
        float previous=0.f, previousAlpha=0.f;
        for (int k=0;k<=1210;++k) {
            const float distance=.1f*float(approaching ? 1250-k : 40+k);
            position=shop+Point{0,distance,0};
            // Once reached, the old waypoint stays gone. Set it again
            // outside the arrival zone to exercise the reverse fade.
            if (!approaching && !hasWaypoint && distance>7.f) hasWaypoint=true;
            const auto wait=app.step(clock+=(k ? 33 : 300));
            if (distance<=7.f) {
                CHECK(!hasWaypoint && pinRemovals==atShop+1);
                CHECK(!pool.used && !app.scene.items[0].id);
                if (previous>0.f) CHECK(previousAlpha<.001f);
                continue;
            }
            CHECK(!wait && pool.used==1 && countModel(markers::cylinder)==1);
            const auto obj=findModel(markers::cylinder);
            const auto p=get<Point>(obj+0x10),s=get<Point>(obj+0x40);
            CHECK(p.x==shopIcon.x && p.y==shopIcon.y && nearValue(p.z,shop.z+.015f));
            CHECK(s.z==4000.f && s.x==s.y && s.x>0);
            const float alpha=get<float>(obj+0x50);
            if (distance>=120.f) CHECK(nearValue(alpha,.2604f));
            else if (distance>80.f) CHECK(alpha>=.1301f && alpha<=.2605f);
            else CHECK(std::abs(alpha-.1302f*fade(7.f,30.f,distance))<.0011f);
            if (previous>0.f) {
                CHECK(approaching ? s.x<=previous : s.x>=previous);
                CHECK(approaching ? alpha<=previousAlpha : alpha>=previousAlpha);
                CHECK(std::abs(s.x-previous)<.028f && std::abs(alpha-previousAlpha)<.003f);
            }
            previous=s.x;
            previousAlpha=alpha;
        }
    }
    CHECK(traces==probed);
    std::puts("Shop, 125 to 4 m and back. Half opacity at 80 to 30 m, fade to 7 m, fixed height and no roof split.");
    position=shop+Point{0,48.4632f,0};
    CHECK(!app.step(clock+=33) && countModel(markers::cylinder)==1);
    walking=seated=false;
    boarding=true;
    hasWaypoint=false;
    CHECK(app.step(clock+33)>0 && !pool.used);
    hasWaypoint=seated=walking=true;
    boarding=false;
    CHECK(!app.clear(0) && !pool.used);
    shopDefinition({});
    position=shop+Point{0,19.2f,0};
    std::puts("57 ft shop: matched icon at 0.977 m from GPS. Single cylinder retained through car and bike boarding, seat and GPS gaps.");
    // A wall and a partial overhang do not reduce either radius.
    shopIcon=shop+Point{1.f,0,1.5f};
    obstacle=true;
    boxMin=shop+Point{-2.f,.75f,-.2f};
    boxMax=shop+Point{4.f,2.f,8.f};
    CHECK(!app.step(clock+200) && pool.used==1);
    const auto full=get<Point>(findModel(markers::cylinder)+0x40);
    CHECK(full.x>3.f && full.x==full.y && full.z==4000.f);
    CHECK(!app.clear(0) && !pool.used);
    shopIcon={};
    canopy=false;
    pin.z=.7f;
    position.z=.7f;
    boxMin=pin+Point{1.f,-4.f,2.5f};
    boxMax=pin+Point{3.f,4.f,3.2f};
    CHECK(!app.step(clock+400) && pool.used==1);
    CHECK(length(get<Point>(findModel(markers::cylinder)+0x40)-full)<.001f);
    CHECK(!app.clear(0));
    boxMin=pin+Point{.5f,-4.f,-.1f};
    boxMax=pin+Point{2.f,4.f,9.f};
    CHECK(!app.step(clock+500) && pool.used==1 && traces==probed);
    CHECK(length(get<Point>(findModel(markers::cylinder)+0x40)-full)<.001f);
    const auto p=get<Point>(findModel(markers::cylinder)+0x10);
    CHECK(p.x==shop.x && p.y==shop.y);
    obstacle=false;
    pin.x+=10;
    CHECK(!app.step(clock+700) && pool.used==1);
    CHECK(get<Point>(findModel(markers::cylinder)+0x40).z==4000.f);
    CHECK(!app.clear(0) && !pool.used && made==removed);
    walking=bike=false;
    pin=saved;
    position={0,0,1};
    setRoute(0);
    std::puts("63 ft shop: single beam from 2.148 m through the 4.889 m canopy. Partial roof, wall and return outdoors passed.");
}
static void waypointArrival(Hook& api) {
    Runtime app{};
    app.hook=api;
    app.gps.base=image;
    const auto saved=pin, origin=position;
    const auto savedWaypoint=hasWaypoint;
    U64 now=1000;
    const auto tick=[&]() { return app.step(now+=100); };
    auto calls=pinRemovals;
    pin={0,76,1};
    hasWaypoint=true;
    setRoute(0);
    position={0,0,1};
    CHECK(!tick() && countModel(markers::cylinder)==1 && countModel(markers::arrow)>0);
    // Passing the road route's final point is not reaching the pin.
    position={84,46,1};
    tick();
    CHECK(hasWaypoint && pinRemovals==calls);
    const auto row=setRoute(0);
    position=pin+Point{0,7.01f,0};
    CHECK(!tick() && hasWaypoint && pinRemovals==calls);
    position=pin+Point{0,7.f,0};
    CHECK(!tick() && !hasWaypoint && pinRemovals==calls+1 && pool.used==0);
    ++calls;
    position={0,0,1};
    tick();
    CHECK(!pool.used && !hasWaypoint && pinRemovals==calls);

    // Empty, corrupt or hidden driving routes must not prevent arrival.
    bike=true;
    position=pin;
    for (int nodes : {0,2,3}) {
        hasWaypoint=true;
        put(row+gps::shown,nodes!=3);
        put(row+gps::size,nodes);
        if (nodes==2) put(row+gps::nodes,std::numeric_limits<float>::infinity());
        tick();
        ++calls;
        CHECK(!pool.used && !hasWaypoint && pinRemovals==calls);
    }
    bike=false;
    setRoute(0);
    hasWaypoint=true;
    position=pin+Point{0,1,4};
    tick();
    CHECK(hasWaypoint && pinRemovals==calls);
    position=pin;
    passenger=true;
    tick();
    passenger=false;
    app.settings.clearWaypoint=false;
    position={0,0,1};
    tick();
    CHECK(countModel(markers::cylinder)==1);
    position=pin;
    tick();
    CHECK(hasWaypoint && pinRemovals==calls && !countModel(markers::cylinder));
    app.settings.clearWaypoint=true;
    app.settings.destination=false;
    tick();
    app.settings.destination=true;
    app.hook.waypointOffAvailable=false;
    tick();
    app.hook.waypointOffAvailable=true;
    CHECK(hasWaypoint && pinRemovals==calls);

    // A real mission at this position must leave the manual pin alone.
    const auto mission=setRoute(1);
    put(mission+gps::position,pin);
    tick();
    CHECK(hasWaypoint && pinRemovals==calls);
    setRoute(0);
    movePinDuringRead={250,29,1};
    tick();
    CHECK(pin.x==250 && hasWaypoint && pinRemovals==calls);
    CHECK(!tick() && countModel(markers::cylinder)==1);
    walking=true;
    std::memset(slots,0,sizeof(slots));
    pin.z=0;
    position={250,29,1};
    noPinGround=true;
    tick();
    noPinGround=false;
    CHECK(hasWaypoint && pinRemovals==calls);
    deferRemoval=true;
    CHECK(tick()>=250 && hasWaypoint && !pool.used && pinRemovals==calls+1);
    deferRemoval=false;
    hasWaypoint=false; // the game commits the previous request
    now+=500;
    tick();
    CHECK(!pool.used && pinRemovals==calls+1);
    hasWaypoint=true;
    tick();
    CHECK(!hasWaypoint && pinRemovals==calls+2);
    CHECK(logText.find("cleared by SET_WAYPOINT_OFF")!=std::string::npos);
    CHECK(!app.clear(0) && made==removed);
    hasWaypoint=savedWaypoint;
    pin=saved;
    position=origin;
    walking=false;
    setRoute(0);
    std::puts("Arrival at 7 m: car, motorcycle and foot. No revival after leaving. Mission, bridge, moved pin, pending removal and GPS interruption passed.");
}
static void busyPreview(Hook& api) {
    Gps<> reader{image};
    markers::Layout want{};
    const Point p{0,30,1};
    want[0]=markers::model(markers::cylinder,p,{},{5,5,50},1,.24f);
    for (int i=1;i<markers::limit;++i) {
        const bool second=i>markers::signs;
        const Point pos{static_cast<float>(i)*3.f,second?140.f:65.f,1.f};
        want[i]=markers::model(markers::arrow,pos,{0,markers::halfPi,0},
            markers::uniform(2.6f),1,second?.273f:.42f);
    }
    for (U64 interval : {16,33,50}) {
        markers::Scene scene{};
        for (int i=0;i<7;++i) CHECK(allocate(markers::arrow,p,1,{},markers::uniform(1),1));
        for (U64 now=0;now<1100;now+=interval) {
            const auto prior=made;
            const auto count=scene.update(api,reader,want,now);
            CHECK(count.goals==1 && count.arrows==40 && count.following==20);
            CHECK(pool.used==48 && !scene.fault);
            if (now) CHECK(made-prior<=markers::signs);
            for (int i=1;i<markers::limit;++i) {
                const float a=scene.items[i].model.opacity;
                CHECK(a<=want[i].opacity && a>0);
                if (now>=300 && now<=350) CHECK(a>.05f && a<.35f);
                if (now>=800) CHECK(a>want[i].opacity-.016f);
            }
        }
        const auto beam=scene.items[0].id;
        scene.promote();
        CHECK(scene.items[0].id==beam && countModel(markers::cylinder)==1);
        scene.promote();
        const auto settled=made;
        scene.update(api,reader,want,1800);
        CHECK(made==settled);
        scene.clear(api,reader);
        CHECK(pool.used==7 && made==removed);
        for (U32 i=0;i<7;++i) freeMarker(i);
    }
    std::printf("40 arrows and goal with 7 game markers at 16/33/50 ms ticks. 16 slots free.\n");
}
static void visualCases() {
    hasWaypoint=true;
    auto row=setRoute(0);
    const Point bend[] = {{0,0,1},{0,26,1},{84,26,1}};
    put(row+gps::nodes,bend);
    pin={82,24,1};
    CHECK(frame()==7 && countModel(markers::cylinder)==1 && !projected);
    const auto created=made;
    for (int i=0;i<10;++i) CHECK(frame()==7 && made==created);
    for (U32 i=1;i<=6;++i) {
        const auto obj=objectAt(i);
        const auto rot=get<Point>(obj+0x30), p=get<Point>(obj+0x10);
        const auto tip=arrowTip(rot);
        CHECK(tip.x>.6f && nearValue(tip.z,0) && p.y>20 && p.z>1);
        CHECK(get<U32>(obj+0x20)==gps::waypointColor);
    }
    row=setRoute(1);
    const Point straight[] = {{0,0,1},{0,12,1},{-1.6f,37,1}};
    put(row+gps::nodes,straight);
    put(row+gps::position,straight[2]);
    put(row+gps::instructionCount,0);
    CHECK(frame()==1 && countModel(markers::cylinder)==1);
    auto goal=findModel(markers::cylinder);
    CHECK(nearValue(get<Point>(goal+0x10).x,-1.6f) && get<U32>(goal+0x20)==0x0490deb3u);
    CHECK(nearValue(get<float>(goal+0x50),.1302f));
    CHECK(!countModel(markers::arrow));
    // Reported scene at 39 feet. Both story points and manual pins use
    // this same cylinder. Even looking below its top must never add a tip.
    put(row+gps::position,Point{0,11.8872f,.70f});
    CHECK(frame()==1 && countModel(markers::cylinder)==1 && !countModel(markers::arrow));
    const auto closeGoal=findModel(markers::cylinder);
    const auto size=get<Point>(closeGoal+0x40);
    CHECK(size.x>1.77f && size.x<1.81f && size.y==size.x && size.z==4000.f);
    CHECK(nearValue(get<Point>(closeGoal+0x10).z,.715f));
    std::printf("39 ft destination: one native cylinder %.2f m wide by %.2f m high, no top arrow.\n",size.x,size.z);
    put(row+gps::position,straight[2]);
    position={0,36,1};
    CHECK(!frame());
    position={0,0,1};
    row=setRoute(2);
    const Point left[] = {{0,0,1},{0,26,1},{-84,26,1}};
    put(row+gps::nodes,left);
    put(row+gps::position,left[2]);
    put(row+gps::instructionCount,0);
    CHECK(frame()==7 && arrowTip(get<Point>(findModel(markers::arrow)+0x30)).x<-.6f);
    std::vector<Point> before;
    for (U32 i=0;i<poolSize;++i)
        if (used(i) && get<U32>(objectAt(i)+8)==markers::arrow)
            before.push_back(get<Point>(objectAt(i)+0x10));
    position={0,23,1};
    const auto expected=std::count_if(before.begin(),before.end(),[](Point p){return approachFactor(p)>0;});
    CHECK(expected>0 && expected<6);
    CHECK(frame()==1+static_cast<size_t>(expected) && countModel(markers::cylinder)==1);
    for (U32 i=0;i<poolSize;++i)
        if (used(i) && get<U32>(objectAt(i)+8)==markers::arrow)
            CHECK(approachFactor(get<Point>(objectAt(i)+0x10))>0);
    position={-14,26,1};
    CHECK(frame()==1 && countModel(markers::cylinder)==1);
    position={0,0,1};
    std::printf("Native calls: left and right turns, destination, no per-frame recreation, arrival cleanup passed.\n");
}
static void uTurnHandoff() {
    const Point saved=pin;
    for (U32 side : {1u,2u}) {
        const float sign=side==1 ? 1.f : -1.f;
        const auto row=setRoute(side==1 ? 0 : 1);
        const Point path[]={{0,0,1},{0,40,1},{6*sign,47,1},{12*sign,40,1},
                            {12*sign,20,1},{12*sign,-24,1},{80*sign,-24,1}};
        Direction steps[3]{};
        const auto trim=[&](U32 skip) {
            std::memcpy(reinterpret_cast<void*>(row+gps::nodes),path+skip,(7-skip)*sizeof(Point));
            put(row+gps::size,7-skip);
            steps[0]={skip ? 0u : 1u,skip ? 3u-skip : 2u,6,side};
            steps[1]={5u-skip,0,2,3-side};
            steps[2]={6u-skip,0,7,0};
            put(row+gps::instructions,reinterpret_cast<Addr>(steps+(skip==3 ? 1 : 0)));
            put(row+gps::instructionCount,skip==3 ? 2 : 3);
        };
        pin=path[6];
        put(row+gps::position,pin);
        hasWaypoint=side==1;
        bike=side==2;
        position=path[0];
        trim(0);
        CHECK(frame()>1 && countModel(markers::cylinder)==1);
        CHECK(logText.find(side==1 ? "U-turn right" : "U-turn left")!=std::string::npos);
        std::vector<Point> arc;
        int next=0;
        for (U32 i=0;i<poolSize;++i) {
            if (!used(i) || get<U32>(objectAt(i)+8)!=markers::arrow) continue;
            const auto p=get<Point>(objectAt(i)+0x10);
            const auto r=get<Point>(objectAt(i)+0x30);
            if (p.y<0) { ++next; CHECK(r.y*sign<0); }
            else { arc.push_back(p); CHECK(r.y*sign>0); }
        }
        CHECK(arc.size()>=5 && next==6);
        for (U32 skip : {1u,2u,3u}) {
            trim(skip);
            position=path[skip];
            cameraAway=(skip==2);
            CHECK(frame()>1);
            int visible=0;
            for (const Point p:arc) {
                if (!approachFactor(p)) continue;
                ++visible;
                bool found=false;
                for (U32 i=0;i<poolSize;++i)
                    if (used(i) && get<U32>(objectAt(i)+8)==markers::arrow &&
                        length(get<Point>(objectAt(i)+0x10)-p)<.001f) found=true;
                CHECK(found);
            }
            CHECK(visible>0 && countModel(markers::arrow)==visible+next);
        }
        position=path[4];
        CHECK(frame()==static_cast<size_t>(next+1) && countModel(markers::arrow)==next);
        std::memset(slots,0,sizeof(slots));
        hasWaypoint=false;
        CHECK(!frame());
    }
    position={0,0,1};
    bike=cameraAway=false;
    pin=saved;
    hasWaypoint=true;
    setRoute(0);
    std::puts("Release ASI / U-turns: waypoint and mission, GPS trimming through apex, 5 m fade and next turn passed.");
}
static void ridingAndWalking() {
    // At rest on a motorcycle, 41 ft to a right turn. The pin is a quarter
    // of a mile away. Slot 0 uses type 4 with x3GPS in this configuration.
    auto row=setRoute(0);
    put(row+gps::kind,static_cast<unsigned char>(4));
    const Point intersection[]={{0,0,1},{0,12.4968f,1},{395,12.4968f,1}};
    put(row+gps::nodes,intersection);
    position={0,0,1};
    hasWaypoint=true;
    bike=true;
    automobile=false;
    pin={402,12,1};
    CHECK(frame()==7 && logText.find("motorbike, goal=created (1), native arrows=6")!=std::string::npos);
    pin={70,395,1};
    CHECK(frame()==7 && countModel(markers::cylinder)==1);
    passenger=true;
    CHECK(!frame() && projected==0);
    passenger=false;
    bike=false;
    automobile=true;
    walking=true;
    CHECK(frame()==1 && countModel(markers::arrow)==0);
    std::memset(slots,0,sizeof(slots));
    pin={0,32,0};
    CHECK(frame()==1 && countModel(markers::arrow)==0);
    CHECK(logText.find("foot, goal=created (1), native arrows=0")!=std::string::npos);
    topHidden=true;
    CHECK(frame()==1 && countModel(markers::arrow)==0);
    topHidden=false;
    const auto unchanged=made;
    cameraAway=true;
    CHECK(frame()==1 && !projected && made==unchanged);
    cameraAway=false;
    CHECK(frame()==1 && !projected && made==unchanged);
    pin={75,1,1};
    CHECK(frame()==1 && nearValue(get<Point>(findModel(markers::cylinder)+0x10).x,75));
    pin={0,-70,1};
    CHECK(frame()==1 && nearValue(get<Point>(findModel(markers::cylinder)+0x10).y,-70));
    const auto before=pinRemovals;
    pin={0,1,1};
    CHECK(!frame() && !hasWaypoint && pinRemovals==before+1);
    hasWaypoint=true;
    pin={0,6.9f,1};
    CHECK(!frame() && !hasWaypoint && pinRemovals==before+2);
    hasWaypoint=true;
    pin={0,18.5f,1};
    CHECK(frame()==1 && countModel(markers::cylinder)==1);
    CHECK(std::abs(get<float>(findModel(markers::cylinder)+0x50)-.0651f)<.001f);
    hasWaypoint=false;
    CHECK(!frame() && projected==0);
    walking=false;
}
static void independentFootPin() {
    // Test the actual ASI during dismount, including the case where
    // the car's route stays allocated but stops drawing on the map.
    const Point saved=pin;
    auto row=setRoute(0);
    pin={0,42,0};
    hasWaypoint=true;
    CHECK(frame()==7 && countModel(markers::cylinder)==1);
    const auto goal=findModel(markers::cylinder);
    walking=true;
    put(row+gps::shown,false);
    const auto checkPin=[&]() {
        CHECK(frame()==1 && countModel(markers::cylinder)==1 && !countModel(markers::arrow));
        const auto obj=findModel(markers::cylinder);
        const Point where=get<Point>(obj+0x10);
        CHECK(where.x==pin.x && where.y==pin.y && get<U32>(obj+0x20)==gps::waypointColor);
    };
    checkPin();
    CHECK(findModel(markers::cylinder)==goal);
    previousVehicle=true;
    checkPin();
    previousVehicle=false;
    // Run the same seated/unseated gap through the loaded ASI. Use the
    // shop points from the 57 ft report and verify every native frame.
    pin={-755.339294f,654.016479f,2.132777f};
    shopIcon={-755.774658f,654.891724f,3.90f};
    shopDefinition(pin);
    position=pin+Point{0,17.4f,0};
    canopy=bike=true;
    const auto atDoor=[&]() {
        CHECK(frame()==1 && countModel(markers::cylinder)==1);
        const auto obj=findModel(markers::cylinder);
        const auto centre=get<Point>(obj+0x10),size=get<Point>(obj+0x40);
        CHECK(centre.x==shopIcon.x && centre.y==shopIcon.y && nearValue(centre.z,pin.z+.015f));
        CHECK(size.x>0 && size.y==size.x && size.z==4000.f && centre.z+size.z>4.89f);
    };
    atDoor();
    const auto stable=made;
    walking=seated=false;
    atDoor();
    boarding=true;
    atDoor();
    seated=seatEmpty=true;
    atDoor();
    boarding=false;
    atDoor();
    seatEmpty=false;
    atDoor();
    put(row+gps::shown,true);
    put(row+gps::size,0);
    atDoor();
    CHECK(made==stable);
    for (float range : {48.4632f,34.4424f,30.f,25.f,18.5f,12.4968f,10.f,7.5f}) {
        position=pin+Point{0,range,0};
        atDoor();
        CHECK(nearValue(get<float>(findModel(markers::cylinder)+0x50),.1302f*fade(7.f,30.f,range)));
    }
    const auto before=pinRemovals;
    position=pin+Point{0,7.f,0};
    CHECK(!frame() && !hasWaypoint && pinRemovals==before+1);
    position=pin+Point{0,12.4968f,0};
    CHECK(!frame() && !hasWaypoint && pinRemovals==before+1);
    hasWaypoint=true;
    atDoor();
    shopDefinition({});
    std::puts("Release ASI: uninterrupted shop cylinder through six mounting frames.");
    canopy=bike=false;
    walking=true;
    shopIcon={};
    position={0,0,1};
    put(row+gps::shown,false);
    put(row+gps::size,3);
    // A personal pin can be moved without ever entering a vehicle.
    pin={4,56,0};
    checkPin();
    put(row+gps::shown,true);
    const Point broken[]={{0,0,0},{0,0,0},{0,0,0}};
    put(row+gps::nodes,broken);
    checkPin();
    put(row+gps::size,Route::maxPoints+1);
    checkPin();
    std::memset(slots,0,sizeof(slots));
    groundBelowFrame=true;
    checkPin();
    groundBelowFrame=false;
    cameraAway=true;
    checkPin();
    cameraAway=false;
    checkPin();
    hasWaypoint=false;
    CHECK(!frame() && projected==0);
    // No vehicle route or valid GPS manager is needed to place a fresh pin.
    put(image+gps::managerRef,Addr{});
    hasWaypoint=true;
    pin={0,120,0};
    checkPin();
    put(image+gps::managerRef,image+gps::managerOffset);
    // Ignore a hidden mission or entity as a source of location data.
    row=setRoute(1,false);
    checkPin();
    put(row+gps::shown,true);
    put(row+gps::kind,static_cast<unsigned char>(2));
    checkPin();
    hasWaypoint=false;
    CHECK(!frame());
    walking=false;
    pin=saved;
    std::printf("Foot pin independent of road visibility and GPS nodes. Dismount, move, view and removal passed.\n");
}
static void missionCases() {
    auto row=setRoute(1);
    hasWaypoint=false;
    walking=true;
    // The true destination is in view. The road endpoint is far to the right.
    put(row+gps::position,missionPoint);
    CHECK(frame()==1 && countModel(markers::arrow)==0);
    put(row+gps::size,0);
    CHECK(frame()==1 && countModel(markers::arrow)==0);
    put(row+gps::position,Point{});
    CHECK(!frame() && !projected);
    put(row+gps::position,missionPoint);
    put(row+gps::size,3);
    for (bool onFoot : {true,false}) {
        walking=onFoot;
        for (int kind : {2,3,5,6,255}) {
            put(row+gps::kind,static_cast<unsigned char>(kind));
            CHECK(!frame() && !projected);
        }
        alignas(16) unsigned char destination[80]{};
        const Addr ref=reinterpret_cast<Addr>(destination);
        put(row+gps::kind,static_cast<unsigned char>(4));
        put(row+gps::destination,Addr{});
        CHECK(!frame());
        put(row+gps::destination,ref);
        put(ref+0x18,marker);
        CHECK(!frame());
        put(ref+8,static_cast<unsigned char>(2));
        CHECK(frame()==(walking ? 1 : 7));
        attached=true;
        CHECK(!frame() && !projected);
        CHECK(!frame() && !projected);
        attached=false;
        noAttachmentData=true;
        CHECK(!frame() && !projected);
        noAttachmentData=false;
        blipExists=false;
        CHECK(!frame() && !projected);
        blipExists=true;
        CHECK(frame()>0);
        put(row+gps::shown,false);
        CHECK(!frame() && !projected);
        put(row+gps::shown,true);
        put(row+gps::destination,Addr{});
    }
    std::memset(slots,0,sizeof(slots));
    CHECK(!frame());
}
// Feed the compiled ASI different model predicates through the mock SDK.
// Include a real-looking road turn in every slot, even in the boat/air cases.
static void vehicleCoverage() {
    const auto savedPin=pin, origin=position;
    const bool savedWaypoint=hasWaypoint;
    walking=passenger=false;
    seated=true;
    struct Case { U64 kind; const char* text; bool road; };
    for (const auto& test : {
         Case{id::isCar,"car",true}, Case{id::isBike,"motorbike",true},
         Case{id::isBicycle,"bicycle",true}, Case{id::isQuad,"quad",true},
         Case{id::isBoat,"boat",false}, Case{id::isJetSki,"jet ski",false},
         Case{id::isPlane,"plane",false}, Case{id::isHeli,"helicopter",false},
         Case{id::isTrain,"train",false}, Case{0,"other vehicle",false}}) {
        bike=test.kind==id::isBike;
        automobile=test.kind==id::isCar;
        extraKind=automobile || bike ? 0 : test.kind;
        hasWaypoint=true;
        const auto row=setRoute(0);
        pin={84,46,.7f};
        position={0,0,1};
        const auto before=roadCalls;
        CHECK(frame()==(test.road ? 7 : 1) && countModel(markers::cylinder)==1);
        CHECK(!projected && countModel(markers::arrow)==(test.road ? 6 : 0));
        CHECK(logText.find(std::string(", ")+test.text+", goal=created (1)")!=std::string::npos);
        const auto calls=classifierCalls;
        for (int i=0;i<8;++i) CHECK(frame()==(test.road ? 7 : 1));
        CHECK(classifierCalls==calls);
        put(row+gps::shown,false);
        CHECK(frame()==1 && countModel(markers::cylinder)==1 && !countModel(markers::arrow));
        std::memset(slots,0,sizeof(slots));
        CHECK(frame()==1 && !projected);
        hasWaypoint=false;
        CHECK(!frame());
        setRoute(1);
        CHECK(frame()==(test.road ? 7 : 1));
        CHECK(countModel(markers::cylinder)==1);
        const auto obj=findModel(markers::cylinder);
        CHECK(get<U32>(obj+0x20)==0x0490deb3u);
        CHECK(test.road || roadCalls==before);
        // No driver privileges from the passenger seat.
        passenger=true;
        CHECK(!frame());
        hasWaypoint=true;
        setRoute(0);
        position=pin;
        const auto removals=pinRemovals;
        CHECK(!frame() && hasWaypoint && pinRemovals==removals);
        passenger=false;
        CHECK(!frame() && !hasWaypoint && pinRemovals==removals+1);
        std::printf("Release ASI / %s: pin (with and without road), mission, arrival, passenger, arrows %d passed.\n",
            test.text,test.road ? 6 : 0);
    }
    // A previous road route must not be used by the same driver after
    // changing to a boat, even before the next 70 ms GPS refresh.
    position={0,0,1};
    pin={84,46,.7f};
    automobile=hasWaypoint=true;
    CHECK(frame()==7);
    extraKind=id::isBoat;
    CHECK(frame()==1 && !countModel(markers::arrow));
    extraKind=0;
    CHECK(frame()==7);
    position.z=14.f;
    CHECK(frame()==1 && !countModel(markers::arrow));
    hasWaypoint=false;
    CHECK(!frame());
    position=origin;
    pin=savedPin;
    hasWaypoint=savedWaypoint;
    std::memset(slots,0,sizeof(slots));
}
static void waterAndFlight() {
    const auto savedPin=pin,origin=position;
    const bool savedWaypoint=hasWaypoint;
    automobile=bike=walking=passenger=false;
    std::memset(slots,0,sizeof(slots));
    floorZ=-24.f;
    seaLevel=2.25f;
    waterHere=true;
    for (auto k : {id::isBoat,id::isJetSki}) {
        extraKind=k;
        hasWaypoint=true;
        floorZ=k==id::isBoat ? -24.f : 14.f; // seabed or bridge deck
        pin={125,5,0};
        position={85,5,seaLevel+.6f};
        CHECK(frame()==1 && !countModel(markers::arrow));
        const auto obj=findModel(markers::cylinder);
        CHECK(nearValue(get<Point>(obj+0x10).z,seaLevel+.015f));
        CHECK(nearValue(get<float>(obj+0x50),.1302f));
        position.x=124;
        pin.z=14.f; // road bridge above the boat
        CHECK(frame()==1 && hasWaypoint);
        pin.z=0;
        CHECK(!frame() && !hasWaypoint);
    }
    hasWaypoint=true;
    pin={125,5,0};
    position={85,5,seaLevel+.6f};
    floorZ=-24.f;
    seaLevel=std::numeric_limits<float>::quiet_NaN();
    CHECK(frame()==1 && get<Point>(findModel(markers::cylinder)+0x10).valid());
    position.x=124;
    frame();
    CHECK(hasWaypoint);
    hasWaypoint=false;
    CHECK(!frame());
    seaLevel=0.f;
    floorZ=.70f;
    waterHere=false;
    std::puts("Release ASI / boat and jet ski: water above seabed, bridge exclusion and water arrival passed.");
    for (auto k : {id::isPlane,id::isHeli}) {
        extraKind=k;
        airborne=hasWaypoint=true;
        pin={100,50,0};
        position={100,50,1250};
        cameraPos=position+Point{-12,1,7};
        CHECK(frame()==1 && hasWaypoint);
        const auto beam=get<Point>(findModel(markers::cylinder)+0x10);
        CHECK(beam.z<position.z-600.f);
        CHECK(beam.z+get<Point>(findModel(markers::cylinder)+0x40).z>position.z);
        CHECK(nearValue(get<float>(findModel(markers::cylinder)+0x50),.2604f));
        position.z=2;
        frame();
        CHECK(hasWaypoint);
        airborne=false;
        CHECK(!frame() && !hasWaypoint);
    }
    std::puts("Release ASI / plane and helicopter: altitude, low flyover, landing and unknown ground pin passed.");
    extraKind=0;
    cameraPos={};
    position=origin;
    pin=savedPin;
    hasWaypoint=savedWaypoint;
    automobile=true;
}
static void distantBeacon() {
    const auto savedPin=pin, origin=position;
    const bool savedWaypoint=hasWaypoint;
    extraKind=id::isPlane;
    hasWaypoint=airborne=true;
    automobile=false;
    const auto before=pinRemovals;
    for (bool story : {false,true}) {
        hasWaypoint=!story;
        auto row=setRoute(story ? 1 : 0);
        const Point goal{135,333,12};
        pin=goal;
        put(row+gps::position,goal);
        // Keep the same target through the camera-distance threshold.
        for (float range : {640.f,649.9f,650.f,650.1f,660.f,1000.f,5000.f,10000.f,16000.f}) {
            float altitude=std::min(range*.4f,2400.f);
            float horizontal=std::sqrt(range*range-altitude*altitude);
            for (float sign : {1.f,-1.f}) {
                position=goal+Point{horizontal*.8f*sign,horizontal*.6f,altitude};
                cameraPos=position;
                cameraAway=sign<0;
                const int calls=cameraLookups;
                CHECK(frame()==1 && countModel(markers::cylinder)==1 && !projected);
                CHECK(cameraLookups==calls+1 && pinRemovals==before);
                const auto obj=findModel(markers::cylinder);
                const auto p=get<Point>(obj+0x10),s=get<Point>(obj+0x40);
                const Point base=goal+Point{0,0,.015f};
                const float factor=std::min(1.f,650.f/length(base-cameraPos));
                const auto expected=cameraPos+(base-cameraPos)*factor;
                if (length(expected-p)>=.005f || length(p-cameraPos)>=650.01f)
                    std::fprintf(stderr,"Far beam at %.2f m: delta %.5f, range %.5f, z %.3f, height %.3f.\n",range,length(expected-p),length(p-cameraPos),p.z,s.z);
                CHECK(length(expected-p)<.005f && length(p-cameraPos)<650.01f);
                CHECK(std::abs(s.z-factor*4000.f)<.01f);
                CHECK(s.x==s.y && s.x>0);
                CHECK(p.z+s.z>cameraPos.z);
                CHECK(nearValue(get<float>(obj+0x50),.2604f));
                if (range>=1000.f) CHECK(s.x/length(p-cameraPos)>.035f);
                CHECK(get<U32>(obj+0x20)==(story ? 0x0490deb3u : gps::waypointColor));
                // No camera rotation or off-screen filtering is involved.
                const auto settled=made;
                cameraAway=!cameraAway;
                CHECK(frame()==1 && made==settled);
            }
        }
        // A missing camera sample must leave a real, anchored beacon.
        cameraPos={};
        CHECK(frame()==1 && nearValue(get<Point>(findModel(markers::cylinder)+0x10).x,goal.x));
    }
    hasWaypoint=cameraAway=airborne=false;
    std::memset(slots,0,sizeof(slots));
    CHECK(!frame() && made==removed);
    extraKind=0;
    pin=savedPin;
    position=origin;
    automobile=true;
    hasWaypoint=savedWaypoint;
    std::puts("Release ASI / flight from 640 m to 16 km: one cylinder, matching camera rays, height, opacity, off-screen lifetime, waypoint and mission passed.");
}
static HMODULE localModule(const wchar_t* name) {
    wchar_t file[1024]{};
    CHECK(GetFullPathNameW(name,1024,file,nullptr));
    auto module = LoadLibraryExW(file,nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!module) std::fprintf(stderr,"LoadLibraryExW failed (%lu) for %ls\n",GetLastError(),file);
    return module;
}
static void testPlugin() {
    HMODULE host = localModule(L"build\\mock\\ViceHook.dll");
    CHECK(host);
    auto accessor = GetProcAddress(host,"mockApi");
    CHECK(accessor);
    Hook* (*getApi)();
    std::memcpy(&getApi,&accessor,sizeof(getApi));
    Hook& api = *getApi();
    setup(api);
    CHECK(api.supported(image));
    version=1;
    CHECK(!api.supported(image));
    version=gameBuild;
    unavailable=id::waypointOff;
    CHECK(api.supported(image) && !api.waypointOffAvailable);
    unavailable=screenNative;
    CHECK(api.supported(image));
    unavailable=0;
    CHECK(api.supported(image));
    Route route{};
    route.count=2; route.slot=0; route.points[1]={72,46,1}; route.colorName=0x2799c363;
    CHECK(api.rgb(route.colorName)==0xd354fe);
    auto dest = api.grounded(pin,route,position);
    CHECK(dest.x==pin.x && dest.y==pin.y && dest.z==.70f);
    missingColor=true;
    CHECK(api.nearest(Settings{}.waypoint,0x50eebe42)==0x50eebe42);
    route.slot=1;
    CHECK(api.nearest(Settings{}.mission,0x2601bee4)==0x2601bee4);
    dest=api.grounded(route.points[1],route,position);
    CHECK(dest.x==72 && dest.y==46 && dest.z==.70f);
    missingColor=false;
    for (U64 native : {id::createMarker,id::removeMarker}) {
        unavailable=native;
        CHECK(!api.supported(image));
    }
    unavailable=0;
    CHECK(api.supported(image));
    markerSetup();
    uTurnGeometry();
    lanesAndAlleys(api);
    arrowApproach(api);
    previewTransition(api);
    movingCorner(api);
    rerouting(api);
    beaconApproach(api,100.f,33,false);
    beaconApproach(api,100.f,16,false);
    beaconApproach(api,180.f,50,false);
    beaconApproach(api,5.f,33,true);
    coveredPin(api);
    waypointArrival(api);
    busyPreview(api);
    parent = ConvertThreadToFiber(nullptr);
    CHECK(parent);
    HMODULE plugin = localModule(L"build\\RouteGuide.asi");
    CHECK(plugin && script);
    child = CreateFiber(0,runScript,nullptr);
    CHECK(child);
    logText.clear();
    auto row = setRoute(0);
    CHECK(frame()==7 && delay==0 && projected==0);
    CHECK(logText.find("native markers on foot and in driven vehicles, opacity 42%")!=std::string::npos);
    CHECK(logText.find("waypoint route, slot 0, 3 points, colour 2799C363")!=std::string::npos);
    for (bool* gate : {&front,&playing,&fading,&switching,&seated,&passenger,&alive,&hasWaypoint}) {
        *gate = !*gate;
        CHECK(!frame() && projected==0);
        *gate = !*gate;
        CHECK(frame()>0);
    }
    cameraAway=true;
    CHECK(frame()==7 && !projected);
    cameraAway=false;
    put(row+gps::shown,false);
    CHECK(frame()==1 && countModel(markers::cylinder)==1 && !projected);
    hasWaypoint=false;
    CHECK(!frame());
    for (int i=1; i<=3; ++i) {
        row=setRoute(i);
        CHECK(frame()>0 && !projected);
        CHECK(logText.find("story route, slot "+std::to_string(i)+", 3 points, colour 0490DEB3")!=std::string::npos);
    }
    position={84,46,1};
    CHECK(!frame() && !projected);
    position={0,0,1};
    put(row+gps::kind,static_cast<unsigned char>(3));
    CHECK(!frame());
    setRoute(1,false);
    CHECK(!frame());
    std::memset(slots,0,sizeof(slots));
    CHECK(!frame());
    broadCorner();
    fullStreet(api);
    visualCases();
    uTurnHandoff();
    ridingAndWalking();
    independentFootPin();
    missionCases();
    vehicleCoverage();
    waterAndFlight();
    distantBeacon();
    CHECK(logText.find("disabled")==std::string::npos);
    CHECK(pool.used==0 && made==removed);
    CHECK(logText.find("identity mismatch")==std::string::npos);
    // The game can reuse a slot while scripts are asleep. Even if it
    // contains the same model at the same place, it must stay untouched.
    setRoute(0);
    hasWaypoint=true;
    pin={0,70,1};
    CHECK(frame()==7);
    CHECK(get<U32>(objectAt(0)+8)==markers::cylinder);
    const auto at=get<Point>(objectAt(0)+0x10);
    freeMarker(0);
    const auto foreign=allocate(markers::cylinder,at,gps::waypointColor,{},markers::uniform(1),1);
    CHECK((foreign>>8)==0 && frame()==8 && used(0));
    cameraAway=true;
    CHECK(frame()==8 && used(0) && countModel(markers::arrow)==6);
    cameraAway=false;
    CHECK(frame()==8);
    // Simulate hot reload with 7 live markers and a foreign one.
    closed=true;
    DeleteFiber(child);
    CHECK(FreeLibrary(plugin) && !script);
    plugin=localModule(L"build\\RouteGuide.asi");
    CHECK(plugin && script);
    child=CreateFiber(0,runScript,nullptr);
    CHECK(child);
    closed=false;
    hasWaypoint=false;
    CHECK(frame()==1 && used(0));
    CHECK(logText.find("Cleared own previous markers.")!=std::string::npos);
    freeMarker(0);
    // Heavy mission activity takes priority. Never fill the game's pool.
    for (U32 i=0;i<48;++i) CHECK(allocate(markers::arrow,at,1,{},markers::uniform(1),1));
    hasWaypoint=true;
    CHECK(frame()==48);
    for (U32 i=0;i<48;++i) freeMarker(i);
    CHECK(frame()==7);
    hasWaypoint=false;
    CHECK(!frame());
    refused=true;
    hasWaypoint=true;
    CHECK(!frame() && logText.find("refused the model")!=std::string::npos);
    CHECK(!frame());
    std::printf("Native marker ownership, pool limits, denial and hot reload passed.\n");
    DeleteFiber(child);
    CHECK(ConvertFiberToThread());
    CHECK(FreeLibrary(plugin) && !script);
    CHECK(FreeLibrary(host));
    std::printf("Release ASI loaded and unloaded using a simulated legacy ViceHook host.\n");
}
} // namespace sim

int main() {
    navigation();
    speedPreview();
    config();
    sim::layout();
    sim::readCases();
    sim::testPlugin();
    CHECK(VirtualFree(reinterpret_cast<void*>(sim::image),0,MEM_RELEASE));
    std::printf("%d offline checks passed.\n",checks);
}
