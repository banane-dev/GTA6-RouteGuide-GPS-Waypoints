#pragma once
#include "roads.hpp"
#include <cstddef>
#include <numbers>

namespace guide::markers {
// The model variant of _CREATE_MARKER has no race trigger, minimap blip or
// navigation side effects. The native copies the data during the call.
constexpr U64 modelType=0x5beaad65474b79d6;
constexpr U32 arrow=0x0c5b4035, cylinder=0x94fdae17;
struct Type { U64 reserved[2]{}; U64 id=modelType; };
inline constexpr Type type{};
struct Model {
    const Type* shape=&type;
    U32 name{}, reserved[3]{};
    Point position{};
    U32 color{}, spare[3]{};
    Point rotation{}, scale{};
    float opacity{};
};
// The object reference points 8 bytes into the request so all vector loads
// in the native are 16-byte aligned, including the first at object + 0x18.
struct alignas(16) Request { U64 pad{}; Model model{}; U64 tail{}; };
static_assert(offsetof(Type,id)==0x10 && offsetof(Request,model)==8);
static_assert(offsetof(Model,name)==8 && offsetof(Model,position)==0x18 &&
    offsetof(Model,color)==0x28 && offsetof(Model,rotation)==0x38 &&
    offsetof(Model,scale)==0x48 && offsetof(Model,opacity)==0x58);
constexpr int signs=20, limit=2*signs+1;
constexpr float beaconHeight=4000.f, drawDistance=650.f;
constexpr float arrowHiddenAt=5.f, arrowFullAt=20.f;
using Layout=std::array<Model,limit>;

// The game retains the entire rotation vector but only passes xyz to the
// renderer (build 1794606036). A finite tag in the unused fourth component
// lets the next script fiber recognise previous instances after Insert.
// No game calls in DllMain and no writes to the game's marker table.
constexpr float tag=std::bit_cast<float>(0x37524731u);
inline Model model(U32 name, Point p, Point rotation, Point scale, U32 color, float a) {
    Model m{};
    m.name=name;
    m.position=p;
    m.rotation=rotation;
    m.rotation.pad=tag;
    m.scale=scale;
    m.color=color;
    m.opacity=std::clamp(a,0.f,1.f);
    return m;
}
// On 1794606036 the chevron spans X/Z, faces -Y and points along +Z.
// The engine builds its basis from radians. With X rotation zero the
// transformed tip is (sin(y) cos(z), sin(y) sin(z), cos(y)).
constexpr float halfPi=std::numbers::pi_v<float>*.5f;
inline float heading(Point d) { return std::atan2(-d.x,d.y); }
inline Point uniform(float v) { return {v,v,v}; }

struct Edge {
    Point position, forward;
    float s;
    Point road{};
    float size=2.6f;
    bool adjusted{};
    float tilt{};
};
struct Bend {
    std::array<Edge,signs> edge{};
    int count{},checked{},adjusted{};
    bool tight{},ramp{},closePass{},uTurn{};
};

// GPS kind 6 often has only an entry, an apex and a return lane. Offsetting
// the two chords like an ordinary turn flattens the crown and bunches up
// the ends. Build one half ellipse between the two outside road edges.
inline Bend returnArc(const Route& route,const Turn& t,const RoadEdges& roads) {
    Bend bend{};
    bend.uTurn=true;
    bend.tight=roads.narrow(t);
    Point entry=t.pivot, exit=route.sample(t.start+t.span);
    const Point lateral=t.approach.right()*t.side;
    Point across=lateral;
    const float gap=dot(exit-entry,across);
    const float advance=dot(exit-entry,t.approach);
    if (t.start<.01f && gap>1.f && advance<-.65f*gap) {
        // After the first node drops, the remaining chord starts at the apex.
        entry=exit-across*(2.f*gap);
    } else if (gap>1.f && std::abs(advance)<.65f*gap) {
        across=horizontal(exit-entry);
    } else {
        // A single point can stand for both lanes on an undivided road.
        const float width=gap>1.f ? gap : std::clamp(roads.inside,3.5f,7.f);
        exit=entry+across*width;
    }
    const auto ahead=across.right()*(-t.side);
    const auto margin=[](float measured) {
        return measured ? std::clamp(measured-.65f,.4f,8.f) : 1.8f;
    };
    const Point start=entry-across*margin(roads.outside);
    const Point end=exit+across*margin(roads.departure);
    const Point centre=(start+end)*.5f;
    const float radius=.5f*dot(end-start,across);
    float apex=0.f;
    for (int i=0;i<=12;++i)
        apex=std::max(apex,dot(route.sample(t.start+t.span*static_cast<float>(i)/12.f)-centre,ahead));
    const float depth=apex>.5f ? std::clamp(apex+1.5f,.65f*radius,1.3f*radius) : radius;
    // A modest rise makes the reversal readable from a low chase camera.
    const float lift=std::clamp(radius*.46f,1.4f,4.25f);
    const float size=std::clamp(radius*.28f,1.25f,2.6f);
    const int half=std::clamp(static_cast<int>(radius/(1.18f*size)+.5f),2,(signs-1)/2);
    bend.count=2*half+1;

    // Equal angles crowd the ends when viewed along the incoming lane.
    // Space by apparent arc length from a fixed approach point, with a
    // little world distance for clearance. Never follow the moving camera.
    const float standOff=std::max(18.f,radius*2.35f);
    const auto point=[&](float u) {
        const float angle=std::numbers::pi_v<float>*u;
        const Point p=centre-across*(radius*std::cos(angle))+ahead*(depth*std::sin(angle));
        return Point{p.x,p.y,.24f+.5f*size+lift*std::sin(angle)};
    };
    constexpr int steps=48;
    float arc[steps+1]{};
    Point prev{}, prevView{};
    for (int j=0;j<=steps;++j) {
        const auto p=point(static_cast<float>(j)/steps);
        const float scale=standOff/std::max(1.f,standOff+dot(p-entry,t.approach));
        const auto view=Point{dot(p-entry,lateral),0,p.z-2.7f}*scale;
        if (j) arc[j]=arc[j-1]+.86f*length(view-prevView)+.14f*length(p-prev);
        prev=p;
        prevView=view;
    }
    int k=1;
    for (int i=0;i<bend.count;++i) {
        const float at=arc[steps]*(static_cast<float>(i)+.42f)/(static_cast<float>(bend.count)-.16f);
        while (k<steps && arc[k]<at) ++k;
        const float u=(static_cast<float>(k-1)+(at-arc[k-1])/(arc[k]-arc[k-1]))/steps;
        const float angle=std::numbers::pi_v<float>*u;
        const float c=std::cos(angle), s=std::sin(angle);
        const float along=t.start+t.span*u;
        const auto road=route.sample(along);
        Point p=point(u);
        p.z+=road.z;
        // Follow the reversal while keeping the faces legible end-on.
        const auto tangent=across*(radius*s)+ahead*(depth*c);
        const float minimum=1.15f*std::abs(dot(tangent,t.approach));
        const auto tip=tangent+lateral*std::max(0.f,minimum-dot(tangent,lateral));
        auto& e=bend.edge[i];
        e={p,horizontal(tip),along,road,size};
        e.tilt=std::atan2(1.12f*lift*c,radius*s);
    }
    return bend;
}

// Smooth the GPS polyline with a moving average. Its derivative is the
// difference of the two ends of the window, so offsets turn with the road.
// This avoids lateral jumps at sparse GPS nodes on a sweeping bend.
inline Bend follow(const Route& route,const Turn& t,const RoadEdges& roads={}) {
    Bend bend{};
    if (!t.side || route.count<2) return bend;
    if (t.uTurn()) return returnArc(route,t,roads);
    const bool wide=t.span>=6.f;
    const float begin=std::max(0.f,t.start-(wide ? 0.f : 5.5f));
    const float end=std::min(route.total(),t.start+(wide ? t.span : 5.5f));
    const float width=wide ? std::clamp(t.span*.39f,6.f,18.f) : 6.f;
    const Point lateral=t.approach.right()*t.side;
    const Corner corner(route,t,roads,begin,end);
    bend.tight=roads.narrow(t);
    bend.ramp=corner.ramp;
    const float size=bend.tight ? 1.65f : 2.6f;
    const int steps=36;
    Edge arc[steps+1]{};
    float at[steps+1]{};
    for (int i=0;i<=steps;++i) {
        const float u=static_cast<float>(i)/steps;
        const float s=begin+(end-begin)*u;
        Point pos{}, tangent{};
        if (corner.enabled) {
            pos=corner.point(u);
            tangent=corner.tangent(u);
            pos.z=route.sample(s).z;
        } else {
            for (int k=0;k<12;++k)
                pos=pos+route.sample(s+width*((static_cast<float>(k)+.5f)/6.f-1.f));
            pos=pos*(1.f/12.f);
            tangent=horizontal(route.sample(s+width)-route.sample(s-width));
            if (dot(tangent,tangent)<.9f) tangent=t.approach;
            const float entry=roads.outside ? roads.outside : (bend.tight ? 1.45f : 5.4f);
            const float exit=bend.tight ? 1.35f : (roads.departure ? roads.departure : entry);
            pos=pos-tangent.right()*(t.side*(entry+(exit-entry)*u));
        }
        pos.z+=size*.5f+(bend.tight ? .18f : .28f);
        // Start turning the first arrow before its tangent would be edge-on.
        // On approach the signs always point toward the instructed side.
        const Point tip=horizontal(tangent+lateral*std::max(0.f,.85f-dot(tangent,lateral)));
        arc[i]={pos,tip,s};
        if (i) at[i]=at[i-1]+length(arc[i].position-arc[i-1].position);
    }
    const float distance=at[steps];
    if (distance<(bend.tight ? 2.f : 4.f) || !std::isfinite(distance)) return bend;
    const float spacing=bend.tight ? 2.05f : (bend.ramp ? 2.6f : 3.f);
    bend.count=std::clamp(static_cast<int>(distance/spacing+.5f),bend.tight ? 2 : 3,signs);
    // Space markers by distance on the OUTSIDE edge, not by GPS point index.
    int k=1;
    for (int i=0;i<bend.count;++i) {
        const float inset=bend.ramp ? .75f : .5f*distance/static_cast<float>(bend.count);
        float s=inset+(distance-2.f*inset)*static_cast<float>(i)/static_cast<float>(bend.count-1);
        while (k<steps && at[k]<s) ++k;
        float u=(s-at[k-1])/std::max(.0001f,at[k]-at[k-1]);
        const auto& a=arc[k-1];
        const auto& b=arc[k];
        const float along=a.s+(b.s-a.s)*u;
        bend.edge[i]={a.position+(b.position-a.position)*u,
            horizontal(a.forward+(b.forward-a.forward)*u),along,route.sample(along),size};
    }
    return bend;
}

// Check each fixed arrow on approach and once more at short range for
// late-streamed objects. Only retract, never extend the row again. Save
// the original GPS samples, since the game trims driven nodes.
inline void fit(Bend& bend,const Hook& hook,Point here,Cells vehicle,int& budget) {
    if (!hook.probesAvailable || !bend.count || (bend.closePass && bend.checked==bend.count)) return;
    const float range=length(here-bend.edge[0].road);
    if (range>130.f) return;
    if (range<=48.f && !bend.closePass) {
        bend.checked=0;
        bend.closePass=true;
    }
    // Include vehicles (e.g. delivery trailers) in yards. In ordinary
    // traffic a passing car must not reshape a whole junction.
    const U32 mask=bend.tight ? 19u : 17u;
    const bool fullHeight=bend.tight || bend.uTurn;
    while (bend.checked<bend.count && budget>=(fullHeight ? 5 : 3)) {
        const int i=bend.checked++;
        auto& e=bend.edge[i];
        if (!e.size) continue;
        const auto markAdjusted=[&] {
            if (!e.adjusted) ++bend.adjusted;
            e.adjusted=true;
        };
        const float pad=(bend.uTurn ? .48f : .36f)*e.size+.16f;
        const Point outward=horizontal(e.position-e.road);
        const float offset=dot(e.position-e.road,outward);
        float allowed=offset;
        if (offset>.05f) {
            const float centreZ=e.position.z-e.road.z;
            const float low=bend.uTurn ? centreZ-.38f*e.size : .48f;
            const float high=bend.uTurn ? centreZ+.38f*e.size : e.size*.82f;
            for (float height : {low,high}) {
                const Point start=e.road+Point{0,0,height};
                const float d=hook.clearance(start,start+outward*(offset+pad),vehicle,mask);
                --budget;
                if (d>=0) allowed=std::min(allowed,d-pad);
            }
        }
        if (allowed<offset-.02f) {
            markAdjusted();
            if (allowed<0) { e.size=0; continue; }
            e.position=e.position-outward*(offset-allowed);
        }
        // Check the whole horizontal span of the chevron as well. If a
        // post or fence still cuts through it, leave that spot empty.
        const Point half=e.forward*pad;
        for (const float vertical : {0.f,-.38f,.38f}) {
            const auto centre=e.position+Point{0,0,vertical*e.size};
            const float open=hook.clearance(centre-half,centre+half,vehicle,mask);
            --budget;
            if (open>=0 && open<2.f*pad-.02f) { e.size=0; markAdjusted(); break; }
            if (!fullHeight) break;
        }
        if (!e.size) continue;
        for (int j=i-1;j>=0;--j) {
            if (!bend.edge[j].size) continue;
            if (length(e.position-bend.edge[j].position)<e.size*.76f) {
                e.size=0;
                markAdjusted();
            }
            break;
        }
    }
}

// A shop pin may be on the door jamb while its map icon is centred.
// Cache only the horizontal correction. Neither walls nor overhead
// surfaces should change the shape or split the beam.
struct BeaconAnchor {
    Point base{}, offset{};
    int pass{};
    void align(const Hook& hook,Point goal,Point here) {
        if (base.x!=goal.x || base.y!=goal.y || std::abs(base.z-goal.z)>.20f) {
            *this={};
            base=goal;
        }
        if (pass==2 || offset.place()) return;
        const float distance=length(goal-here);
        const int phase=distance<=55.f ? 2 : distance<=150.f ? 1 : 0;
        if (phase<=pass) return;
        pass=phase;
        const auto icon=hook.shopCentre(goal);
        if (icon.place()) offset=icon-goal;
    }
};

inline Layout arrange(const Guide& plan,Point here,const Bend& bend,
                      const Bend& following={},Point iconOffset={},const Settings& cfg={}) {
    Layout want{};
    // Keep active native models ready in every direction. Only the game
    // clips them to the camera, so panning never resets the marker lifetime.
    if (plan.pinAlpha>0.f) {
        const float distance=length(plan.target-here);
        // Keep the long-range diameter. Taper more quickly in the final
        // metres so the approaching column does not fill the camera.
        const float diameter=std::min(576.f,(2.8f+(distance-12.f)*.036f)*cfg.beaconWidth)*fade(0.f,20.f,distance);
        want[0]=model(cylinder,plan.target+iconOffset+Point{0,0,.015f},{},
                      {diameter,diameter,beaconHeight},plan.color,plan.pinAlpha*cfg.beaconOpacity);
    }
    const auto row=[&](const Turn& t,float opacity,const Bend& arc,int offset) {
        if (opacity<=.005f || !t.side) return;
        // The entire row is fixed in world space. GTA clips each model.
        // Edge.s belongs to the original GPS snapshot, never a later one.
        for (int i=0;i<arc.count;++i) {
            const Edge& e=arc.edge[i];
            if (e.size<=0) continue;
            // Measure to each fitted arrow on the road plane. Its mounting
            // height and the chase camera must not shift the 5 m cutoff.
            const auto delta=e.position-here;
            const float distance=std::sqrt(delta.x*delta.x+delta.y*delta.y);
            const float proximity=fade(arrowHiddenAt,arrowFullAt,distance);
            if (proximity<=0.f) continue; // Empty slot releases the native marker this tick.
            const float bank=t.side*halfPi;
            const Point rotation{0,bank-t.side*e.tilt,heading(e.forward)+bank};
            const float a=opacity*proximity*((i==0 || i==arc.count-1) ? .72f : 1.f);
            want[1+offset+i]=model(arrow,e.position,rotation,uniform(e.size),plan.color,a);
        }
    };
    row(plan.turn,plan.turnAlpha,bend,0);
    row(plan.second,plan.secondAlpha,following,signs);
    return want;
}

// Keep a single native cylinder near enough to draw on long trips.
// Scaling every point about the camera by the same positive factor
// preserves the viewing rays to the foot, the top and the entire rim.
// Never use this render position for routing, arrival or height queries.
inline void bringIntoRange(Model& m,Point camera) {
    if (!camera.place()) return;
    const auto offset=m.position-camera;
    const float distance=length(offset);
    if (distance<=drawDistance) return;
    const float factor=drawDistance/distance;
    m.position=camera+offset*factor;
    m.scale=m.scale*factor;
}

// Read-only checks for the exact build accepted by Hook::supported. A
// handle contains the pool index above a 7-bit allocation generation.
// Recheck the object itself as well, even after a save or a hot reload.
constexpr Addr poolRef=0x7c30a20, managerRef=0x9aa53b0, modelVtable=0x6353fc0;
constexpr Addr modelsRef=0x999f450;
struct Pool {
    Addr entries{};
    U32 stride{}, capacity{}, used{}, padding{};
    Addr extra{}, next{}, flags{};
};
static_assert(offsetof(Pool,flags)==0x28);
struct Registry {
    const Gps<>& reader;
    Pool pool{};
    bool open() {
        Addr ref{},manager{};
        unsigned char ready{};
        return reader.read(reader.base+managerRef,manager) && plausible(manager,32) &&
               reader.read(reader.base+poolRef+8,ready) && ready &&
               reader.read(reader.base+poolRef,ref) && reader.read(ref,pool) &&
               pool.stride==0x50 && pool.capacity==64 && pool.used<=pool.capacity &&
               plausible(pool.entries,pool.stride*pool.capacity) &&
               plausible(pool.flags,4*pool.capacity);
    }
    bool modelsAvailable() const {
        Addr list{};
        unsigned short count{};
        if (!reader.read(reader.base+modelsRef,list) || !reader.read(reader.base+modelsRef+8,count)
            || !count || count>32 || !plausible(list,count*16)) return false;
        bool arrowFound=false, cylinderFound=false;
        for (unsigned i=0;i<count;++i) {
            U32 key{};
            Addr data{};
            if (!reader.read(list+i*16,key) || !reader.read(list+i*16+8,data)) return false;
            if (data && key==arrow) arrowFound=true;
            if (data && key==cylinder) cylinderFound=true;
        }
        return arrowFound && cylinderFound;
    }
    U32 handle(U32 index) const {
        U32 flags{};
        if (index>=pool.capacity || !reader.read(pool.flags+index*4,flags) ||
            (flags&0xffffffu)!=0xffffffu) return 0;
        return (index<<8)|((flags>>24)&127u);
    }
    bool owned(U32 id,const Model* expected=nullptr) const {
        const U32 index=id>>8;
        if (!id || id!=handle(index)) return false;
        Addr object{},vt{};
        U32 name{};
        Point rotation{},p{};
        if (!reader.read(pool.entries+index*pool.stride+0x40,object) ||
            !plausible(object,0x54) || !reader.read(object,vt) || vt!=reader.base+modelVtable ||
            !reader.read(object+8,name) || (name!=arrow && name!=cylinder) ||
            !reader.read(object+0x30,rotation) || rotation.pad!=tag ||
            !reader.read(object+0x10,p) || !p.valid()) return false;
        return (!expected || (name==expected->name && length(p-expected->position)<.01f)) &&
               handle(index)==id;
    }
};
} // namespace guide::markers
