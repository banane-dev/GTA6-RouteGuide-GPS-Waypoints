#pragma once
#include "gps.hpp"
#include <bit>
#include <cstdio>

namespace guide {
// GTA VI NativeDB, ScriptHook VI / ViceHook. Entity and vector arguments
// occupy two cells. The model identifier must retain all 64 bits.
namespace id {
constexpr U64 switching=0xad6886e212df34e0, fadedIn=0x0430b50dc8065bd9;
constexpr U64 gameplay=0xb7cb1bed799f158e, playerPed=0x6471f11ff69d8a77;
constexpr U64 entityExists=0xd1f0e9882bd42914, dead=0x7736afc7cce82124;
constexpr U64 onFoot=0x4c80a64dfe011982, vehicle=0xe5d157829f6b52fe;
constexpr U64 gettingIn=0xa8ddb87144f9d4d4;
constexpr U64 seat=0x8f49ac9944bf22dd, model=0x6def2c9a2589560c, isCar=0x53852e42645e00e9;
constexpr U64 isBike=0xdeda33888cce42e0, isBicycle=0xd7ca5ae9d45f5198, isQuad=0xeafceb0e8164eabf;
constexpr U64 isBoat=0xa48bc4ea86630383, isJetSki=0xb9874e62fb539c94, isTrain=0x3e120e8b03f73707;
constexpr U64 isPlane=0x535078529427c5e3, isHeli=0x6241eb3f464a92e9, inAir=0xb68dff497791c813;
constexpr U64 waterHeight=0x5d9d3fc0230c96f5, cameraCoords=0x13d4be90acad1fda;
constexpr U64 blipExists=0xbf7f4c4e327d05e8, attached=0x7072a1e116098987, blipCoords=0x684259fcdfe3ce68;
constexpr U64 nearestGroup=0x19ae747e17a5c889, groupPos=0x46672075b8e14e2e, groupType=0xf3d1e646c85d1103;
constexpr U64 groupEnabled=0xabb2fee2751f2952, groupHidden=0xd1bbe23ba6fe756f;
constexpr U64 coords=0x6c660bb25792a0f9, speed=0x5acc207e04945aef;
constexpr U64 waypoint=0x3954a11bdfd4e440, pin=0x3c0878c4d64cf2f8;
constexpr U64 waypointOff=0xfdf2cbc60573be17;
constexpr U64 ground=0x9ce61954d5d63565, color=0x05064e36467e22d2;
constexpr U64 createMarker=0x3ee3a8edb00c611a, removeMarker=0xad5de3c4d6cd6a2c;
constexpr U64 road=0x03ac94f6eda40b54;
constexpr U64 probe=0x5ce1aa79c886f927, probeResult=0xaef704e212175383;
constexpr U64 required[] = {switching,fadedIn,gameplay,playerPed,entityExists,dead,onFoot,
    vehicle,seat,model,isCar,isBike,coords,speed,waypoint,pin,createMarker,removeMarker};
}
struct Cells {
    U64 a{}, b{};
    bool operator==(const Cells&) const = default;
    explicit operator bool() const { return (a|b)!=0; }
};
enum class Mode { inactive, foot, boarding, car, bike, bicycle, quad, boat, jetSki, plane, heli, train, other };
struct Viewer {
    Cells subject{};
    Mode mode{};
    bool driving() const {
        return mode!=Mode::inactive && mode!=Mode::foot && mode!=Mode::boarding;
    }
    bool road() const {
        return mode==Mode::car || mode==Mode::bike || mode==Mode::bicycle || mode==Mode::quad;
    }
    bool watercraft() const { return mode==Mode::boat || mode==Mode::jetSki; }
    bool aircraft() const { return mode==Mode::plane || mode==Mode::heli; }
    const char* name() const {
        switch (mode) {
        case Mode::car: return "car";
        case Mode::bike: return "motorbike";
        case Mode::bicycle: return "bicycle";
        case Mode::quad: return "quad";
        case Mode::boat: return "boat";
        case Mode::jetSki: return "jet ski";
        case Mode::plane: return "plane";
        case Mode::heli: return "helicopter";
        case Mode::train: return "train";
        case Mode::other: return "other vehicle";
        case Mode::boarding: return "boarding";
        case Mode::foot: return "foot";
        default: return "inactive";
        }
    }
};

struct Hook {
    HMODULE dll{};
    void (*reg)(HMODULE,void(*)()){};
    void (*unreg)(HMODULE){};
    void (*wait)(DWORD){};
    void (*log)(const char*){};
    U32 (*build)(){};
    void* (*image)(){};
    BOOL (*exists)(U64){};
    void (*begin)(U64){};
    void (*push)(U64){};
    U64* (*call)(){};
    BOOL (*inView)(){};
    bool groundAvailable{}, colorAvailable{}, blipsAvailable{}, roadsAvailable{}, probesAvailable{};
    bool boardingAvailable{}, groupsAvailable{}, waypointOffAvailable{};
    bool cameraAvailable{}, waterAvailable{}, airAvailable{};
    U64 classifiedModel{};
    Mode classifiedMode=Mode::other;

    template<class T> bool bind(const char* name, T& out) {
        const auto fn = GetProcAddress(dll,name);
        static_assert(sizeof(out)==sizeof(fn));
        std::memcpy(&out,&fn,sizeof(fn));
        return out!=nullptr;
    }
    bool attach() {
        dll = GetModuleHandleW(L"ViceHook.dll");
        if (!dll) return false;
        bind("gameInView",inView);
        return bind("scriptRegister",reg) && bind("scriptUnregister",unreg) &&
            bind("scriptWait",wait) && bind("logLine",log) &&
            bind("getGameVersion",build) && bind("getGameBase",image) &&
            bind("nativeExists",exists) && bind("nativeInit",begin) &&
            bind("nativePush64",push) && bind("nativeCall",call);
    }
    bool supported(Addr base) {
        IMAGE_DOS_HEADER dos{};
        IMAGE_NT_HEADERS64 nt{};
        Memory m{};
        if (build()!=gameBuild || !plausible(base,imageSize) ||
            !m.copy(base,&dos,sizeof(dos)) || dos.e_magic!=IMAGE_DOS_SIGNATURE ||
            dos.e_lfanew<64 || dos.e_lfanew>4096 || !m.copy(base+dos.e_lfanew,&nt,sizeof(nt)) ||
            nt.Signature!=IMAGE_NT_SIGNATURE || nt.FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64 ||
            nt.FileHeader.TimeDateStamp!=gameBuild || nt.OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
            nt.OptionalHeader.SizeOfImage!=imageSize) {
            log("RouteGuide: expected GTA VI 1.0.2.1 (1794606036). Disabled.");
            return false;
        }
        for (auto native : id::required) {
            if (exists(native)) continue;
            char msg[100];
            std::snprintf(msg,sizeof(msg),"RouteGuide: missing native %016llX. Disabled.",native);
            log(msg);
            return false;
        }
        classifiedModel=0;
        cameraAvailable=exists(id::cameraCoords)!=FALSE;
        waterAvailable=exists(id::waterHeight)!=FALSE;
        airAvailable=exists(id::inAir)!=FALSE;
        groundAvailable = exists(id::ground)!=FALSE;
        roadsAvailable = exists(id::road)!=FALSE;
        probesAvailable = exists(id::probe) && exists(id::probeResult);
        boardingAvailable = exists(id::gettingIn)!=FALSE;
        waypointOffAvailable = exists(id::waypointOff)!=FALSE;
        if (!waypointOffAvailable) log("RouteGuide: SET_WAYPOINT_OFF unavailable. Leaving pin removal to the game.");
        groupsAvailable = exists(id::nearestGroup) && exists(id::groupPos) && exists(id::groupType) &&
                          exists(id::groupEnabled) && exists(id::groupHidden);
        colorAvailable = exists(id::color)!=FALSE;
        blipsAvailable = exists(id::blipExists) && exists(id::attached) && exists(id::blipCoords);
        if (!blipsAvailable) log("RouteGuide: no blip attachment check. Skipping mission blips.");
        return true;
    }

    template<class R=U32, class... A> R invoke(U64 native, A... args) const {
        begin(native);
        (push(static_cast<U64>(args)), ...);
        const U64* cells = call();
        R result{};
        if (cells) std::memcpy(&result,cells,sizeof(result));
        return result;
    }
    template<class... A> bool yes(U64 native, A... args) const {
        return (invoke(native,args...) & 255)!=0;
    }
    Mode vehicleMode(U64 model) {
        // The driver seat establishes control. Model tests decide only
        // which guidance applies. Unknown vehicles still get the goal.
        if (!model) return Mode::other;
        if (model==classifiedModel) return classifiedMode;
        classifiedModel=model;
        classifiedMode=Mode::other;
        static constexpr struct { U64 native; Mode mode; } kinds[] = {
            {id::isPlane,Mode::plane},{id::isHeli,Mode::heli},
            {id::isJetSki,Mode::jetSki},{id::isBoat,Mode::boat},{id::isTrain,Mode::train},
            {id::isBicycle,Mode::bicycle},{id::isQuad,Mode::quad},
            {id::isBike,Mode::bike},{id::isCar,Mode::car}
        };
        for (auto k:kinds) {
            if (exists(k.native) && yes(k.native,model)) {
                classifiedMode=k.mode;
                break;
            }
        }
        return classifiedMode;
    }
    Viewer viewer(Cells lastWalker={}) {
        if ((inView && !inView()) || yes(id::switching) || !yes(id::fadedIn) || !yes(id::gameplay)) return {};
        const Cells ped = invoke<Cells>(id::playerPed);
        if (!ped || !yes(id::entityExists,ped.a,ped.b) || yes(id::dead,ped.a,ped.b,0)) return {};
        // A vehicle reference may linger after dismounting. Use the ped
        // as soon as the game reports the player on foot.
        if (yes(id::onFoot,ped.a,ped.b)) return {ped,Mode::foot};
        // Between leaving the pavement and claiming the seat the player's
        // vehicle or driver handle can be empty for several script ticks.
        // A confirmed boarding animation is also a valid view of the pin.
        const auto boarding=[&]() -> Viewer {
            if (boardingAvailable && yes(id::gettingIn,ped.a,ped.b)) return {ped,Mode::foot};
            return ped==lastWalker ? Viewer{ped,Mode::boarding} : Viewer{};
        };
        const Cells car = invoke<Cells>(id::vehicle,ped.a,ped.b,0);
        if (!car || !yes(id::entityExists,car.a,car.b)) return boarding();
        const auto driver=invoke<Cells>(id::seat,car.a,car.b,-1);
        if (!driver) return boarding();
        if (driver!=ped) return {};
        const auto model = invoke<U64>(id::model,car.a,car.b);
        return {car,vehicleMode(model)};
    }
    U32 rgb(U32 name) const {
        if (!name || !colorAvailable) return 0;
        alignas(16) U32 c[4][4]{};
        invoke(id::color,name,reinterpret_cast<Addr>(c[0]),reinterpret_cast<Addr>(c[1]),
               reinterpret_cast<Addr>(c[2]),reinterpret_cast<Addr>(c[3]));
        if (c[0][0]>255 || c[1][0]>255 || c[2][0]>255) return 0;
        const U32 rgbValue = (c[0][0]<<16) | (c[1][0]<<8) | c[2][0];
        return rgbValue==0x00ff00 ? 0 : rgbValue;
    }
    // The marker takes a colour name. Only convert a user-defined RGB
    // fallback, and resolve it against the player's actual HUD palette.
    U32 nearest(U32 requested, U32 fallback) const {
        int best=3*256*256;
        for (U32 name : {0x50eebe42u,0x2601bee4u,0xd19f3df6u,0x291b1928u,0x2799c363u,
                         0x067fa8f3u,0x95d04beau,0x598c0df7u,0x780b9ebbu,0xfd7c0139u}) {
            const U32 value=rgb(name);
            if (!value) continue;
            int diff=0;
            for (int shift : {0,8,16}) {
                int delta=int((value>>shift)&255)-int((requested>>shift)&255);
                diff+=delta*delta;
            }
            if (diff<best) { best=diff; fallback=name; }
        }
        return fallback;
    }
    // Resolve the actual point of interest. A route end alone cannot tell a
    // stationary vehicle from a destination, even when it stays still for ages.
    bool location(const Gps<>& gpsReader,const Header& h, Point& target) const {
        if (!h.slot) {
            if (!yes(id::waypoint)) return false;
            target = invoke<Point>(id::pin);
            return Point{target.x,target.y,0}.place();
        }
        if (h.type==gps::coordinates)
            return gpsReader.read(h.row+gps::position,target) && target.place();
        U32 handle{}, confirm{};
        if (!blipsAvailable || !gpsReader.missionBlip(h,handle) || !yes(id::blipExists,handle)) return false;
        begin(id::attached);
        push(handle);
        const auto* attached = call();
        if (!attached || (*attached & 255)) return false;
        target = invoke<Point>(id::blipCoords,handle);
        return target.place() && gpsReader.missionBlip(h,confirm) && handle==confirm &&
               yes(id::blipExists,handle);
    }
    // A selected shop has a navigation point and a separate world icon.
    // Only borrow horizontal coordinates from an enabled nearby shop.
    // Keep the GPS destination, arrival checks and floor level unchanged.
    Point shopCentre(Point floor) const {
        if (!groupsAvailable) return {};
        const auto at=std::bit_cast<Cells>(floor+Point{0,0,1.25f});
        const auto key=invoke(id::nearestGroup,at.a,at.b,std::bit_cast<U32>(2.5f),0);
        if (!key || invoke(id::groupType,key)!=3 || !yes(id::groupEnabled,key) ||
            yes(id::groupHidden,key)) return {};
        const auto live=invoke<Point>(id::groupPos,key);
        if (!live.place() || length(live-floor)>3.5f) return {};
        auto icon=Gps<>{reinterpret_cast<Addr>(image())}.mapIcon(key);
        if (!icon.place()) icon=live;
        if (!icon.place() || icon.z-floor.z>3.f || icon.z-floor.z<-.30f) return {};
        icon.z=floor.z;
        icon.pad=0;
        const float gap=length(icon-floor);
        return gap>.06f && gap<=1.65f ? icon : Point{};
    }
    bool surface(Point from,float& height) const {
        alignas(16) float z[4]{}, normal[8]{};
        const auto v=std::bit_cast<Cells>(from);
        if (!yes(id::ground,v.a,v.b,reinterpret_cast<Addr>(z),reinterpret_cast<Addr>(normal)) ||
            !std::isfinite(z[0]) || z[0]>from.z+.05f) return false;
        height=z[0];
        return true;
    }
    // GET_WATER_HEIGHT_NO_WAVES uses a vector and an aligned output
    // slot. The still surface keeps a destination steady in waves.
    bool waterSurface(Point at,float& height) const {
        if (!waterAvailable || !at.valid()) return false;
        alignas(16) float out[4]{NAN};
        const auto v=std::bit_cast<Cells>(at);
        if (!yes(id::waterHeight,v.a,v.b,reinterpret_cast<Addr>(out)) ||
            !std::isfinite(out[0]) || std::abs(out[0])>900.f) return false;
        height=out[0];
        return true;
    }
    // Test the real personal pin. Neither the route end nor a distant
    // rendering of the beam is evidence of arrival.
    bool atWaypoint(Point here,Point pin,Viewer who) const {
        const auto delta=pin-here;
        if (!here.place() || !std::isfinite(pin.z) ||
            delta.x*delta.x+delta.y*delta.y>arrivalDistance*arrivalDistance) return false;
        if (who.aircraft() && (!airAvailable || yes(id::inAir,who.subject.a,who.subject.b)))
            return false;
        const bool unknown=pin.z==0.f || std::abs(pin.z)>900.f;
        float water{};
        if (who.watercraft() && waterSurface({pin.x,pin.y,here.z+1.f},water) &&
            (unknown || pin.z<=water)) {
            pin.z=water;
        } else if (unknown) {
            if (!groundAvailable || !surface({pin.x,pin.y,here.z+1.f},pin.z)) return false;
        }
        return std::abs(pin.z-here.z)<=3.f;
    }
    Point grounded(Point t, const Route& route, Point here, Point previousPin={},Viewer who={}) const {
        t.pad=0;
        const bool unknownHeight = !t.valid() || t.z==0 || std::abs(t.z)>900.f;
        const bool offRoad=who.driving() && !who.road();
        const float dx=t.x-here.x,dy=t.y-here.y;
        const bool nearby=dx*dx+dy*dy<210.f*210.f;
        // Never start an unlocated map pin at the pilot's altitude.
        // Leave its X/Y untouched, including when a road ends elsewhere.
        if (unknownHeight) {
            const bool samePin=previousPin.place() && previousPin.x==t.x && previousPin.y==t.y;
            t.z=route.count>=2 ? route.points[route.count-1].z : samePin ? previousPin.z :
                offRoad ? 0.f : here.z;
        }
        float water{};
        const bool wet=offRoad && nearby && (unknownHeight || who.watercraft()) &&
            waterSurface({t.x,t.y,who.watercraft() ? here.z+1.f : t.z},water);
        // A downward sample can hit a bridge deck above a canal. With no
        // authored elevation, boats use the same surface as the arrival check.
        if (wet && who.watercraft() && unknownHeight) return {t.x,t.y,water};
        if (groundAvailable && nearby) {
            const float up=unknownHeight && !route.count ? 9.f : 3.f;
            float upper{},floor{};
            if (unknownHeight && offRoad) {
                if (surface({t.x,t.y,950.f},floor)) t.z=floor;
            } else if (surface(t+Point{0,0,up},upper)) {
                if (upper>t.z+.8f) {
                    // A canopy can be the first surface below the high
                    // query. Search underneath it near the supplied floor.
                    if (surface(t+Point{0,0,.60f},floor) && std::abs(floor-t.z)<2.f) t.z=floor;
                } else if (std::abs(upper-t.z)<up+1.f) t.z=upper;
            }
        }
        if (wet) t.z=std::max(t.z,water);
        return t;
    }
    bool onRoad(Point p) const {
        if (!roadsAvailable || !p.valid()) return false;
        const auto v=std::bit_cast<Cells>(p);
        return yes(id::road,v.a,v.b,0,0);
    }
    // Consume a synchronous shape test immediately. Ignore our vehicle.
    // Keep the result buffers aligned even for a trace that hits nothing.
    float clearance(Point from,Point to,Cells ignore,U32 mask) const {
        const auto a=std::bit_cast<Cells>(from),b=std::bit_cast<Cells>(to);
        const auto handle=invoke(id::probe,a.a,a.b,b.a,b.b,mask,ignore.a,ignore.b,4);
        if (!handle) return -1.f;
        alignas(16) U64 struck[2]{~U64{},0};
        alignas(16) Point hit{},normal{};
        alignas(16) Cells entity{};
        const auto status=invoke(id::probeResult,handle,reinterpret_cast<Addr>(struck),
            reinterpret_cast<Addr>(&hit),reinterpret_cast<Addr>(&normal),reinterpret_cast<Addr>(&entity),1);
        if (status!=2 || static_cast<U32>(struck[0])>1) return -1.f;
        if (!(struck[0]&1)) return length(to-from);
        return hit.valid() ? length(hit-from) : -1.f;
    }
};
} // namespace guide
