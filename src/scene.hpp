#pragma once
#include "markers.hpp"

namespace guide::markers {
constexpr U64 entryFadeMs=550;
struct Item {
    U32 id{};
    Model model{};
    U64 nextChange{}, born{};
    bool matches(const Model& m,U64 now) const {
        // Near a real pin tolerate surface noise. A far beam follows the
        // camera and needs a tighter bound at the draw-distance transition.
        const bool anchored=m.name==cylinder && m.scale.z==beaconHeight && model.scale.z==beaconHeight;
        if (m.name!=model.name || m.color!=model.color ||
            length(m.position-model.position)>(anchored ? .15f : .01f) ||
            m.rotation.x!=model.rotation.x || m.rotation.y!=model.rotation.y ||
            std::abs(std::remainder(m.rotation.z-model.rotation.z,4.f*halfPi))>.12f) return false;
        // The large, nearby beacon shows even small steps in diameter.
        // Ignore subpixel noise at rest, but never throttle a moving goal.
        if (m.name==cylinder)
            return std::abs(m.scale.x-model.scale.x)<.0002f*m.scale.x &&
                   std::abs(m.scale.y-model.scale.y)<.0002f*m.scale.y &&
                   std::abs(m.scale.z-model.scale.z)<.0002f*m.scale.z &&
                   std::abs(m.opacity-model.opacity)<.001f;
        // A vehicle can cover several metres during the entry fade's 45 ms
        // refresh interval. Track dimming and settled arrows every tick.
        const bool entering=m.opacity>=model.opacity && now-born<entryFadeMs;
        if (entering && now<nextChange) return true;
        const float tolerance=entering ? std::min(m.opacity*.15f,.015f) : .001f;
        return std::abs(m.opacity-model.opacity)<tolerance &&
               std::abs(m.scale.x-model.scale.x)<.08f*m.scale.x &&
               std::abs(m.scale.z-model.scale.z)<.08f*m.scale.z;
    }
};
struct Result { int goals{}, arrows{}, following{}; bool requested{}; };
struct Scene {
    std::array<Item,limit> items{};
    bool checked{}, fault{}, warned{};
    U64 retry{};
    int refreshFrom=1;
    Point beaconOrigin{};
    float diameter{};
    U64 sampleTime{};
    bool sizeBeacon(Model& m,const Item& item,U64 now) {
        const bool same=item.id && item.model.name==cylinder && item.model.color==m.color &&
            length(beaconOrigin-m.position)<.15f;
        beaconOrigin=m.position;
        // Filter actual elapsed time, independently of native replacements.
        // Never animate between two pins, across a teleport or after a pause.
        const U64 dt=now-sampleTime;
        if (same && dt<=250 && std::abs(diameter-m.scale.x)<1.8f) {
            const float blend=-std::expm1(-static_cast<float>(dt)/55.f);
            diameter+=(m.scale.x-diameter)*blend;
        } else diameter=m.scale.x;
        sampleTime=now;
        m.scale.x=m.scale.y=diameter;
        return same;
    }
    bool any() const {
        for (const auto& entry:items) if (entry.id) return true;
        return false;
    }
    // Keep handles and fade clocks when a preview becomes the main turn.
    void promote() {
        for (int i=1;i<=signs;++i) std::swap(items[i],items[i+signs]);
    }
    void release(const Hook& hook, const Registry& registry, Item& entry) {
        if (registry.owned(entry.id,&entry.model)) hook.invoke(id::removeMarker,entry.id);
        entry={};
    }
    void clear(const Hook& hook, const Gps<>& gpsReader) {
        refreshFrom=1;
        if (!any()) return;
        Registry registry{gpsReader};
        if (!registry.open()) return;
        for (auto& entry:items) if (entry.id) release(hook,registry,entry);
    }
    bool initialise(const Hook& hook, const Registry& registry) {
        if (checked) return true;
        if (!registry.modelsAvailable()) return false;
        checked=true;
        int removed=0;
        for (U32 i=0;i<registry.pool.capacity;++i) {
            U32 handle=registry.handle(i);
            if (registry.owned(handle)) {
                hook.invoke(id::removeMarker,handle);
                ++removed;
            }
        }
        hook.log(removed ? "RouteGuide: native marker models ready. Cleared own previous markers."
                         : "RouteGuide: native race chevron and cylinder available.");
        return true;
    }
    Result update(const Hook& hook,const Gps<>& gpsReader,const Layout& want,U64 now,Point camera={}) {
        Result result{};
        result.requested=want[0].name!=0;
        Registry registry{gpsReader};
        if (!registry.open() || !initialise(hook,registry)) {
            if (!warned) {
                hook.log("RouteGuide: waiting for native marker manager and models.");
                warned=true;
            }
            return result;
        }
        // Keep 16 slots for story scripts. Alpha is fixed at creation, so
        // limit native refreshes during a fade and keep settled handles.
        const U32 maxUsed=registry.pool.capacity-16;
        U32 used=registry.pool.used;
        bool released=false;
        int refreshed=0;
        const int start=refreshFrom;
        refreshFrom=1;
        for (int n=0;n<limit;++n) {
            // The goal is always first. Rotate at the refresh limit so the
            // last arrows also fade smoothly at lower frame rates.
            const int i=n==0 ? 0 : 1+(start+n-2)%(2*signs);
            Item& item=items[i];
            Model m=want[i];
            if (item.id && !registry.owned(item.id,&item.model)) item={};
            if (!m.name) {
                if (item.id) {
                    release(hook,registry,item);
                    released=true;
                }
                continue;
            }
            // Smooth the actual world diameter first. Movement of the
            // camera cannot reset the lifetime of a distant destination.
            const bool sameGoal=m.name==cylinder && sizeBeacon(m,item,now);
            if (m.name==cylinder) bringIntoRange(m,camera);
            const bool same=item.id && m.name==arrow && item.model.name==arrow &&
                m.color==item.model.color && m.rotation.y==item.model.rotation.y &&
                length(m.position-item.model.position)<5.f;
            const U64 born=same ? item.born : now;
            if (m.name==arrow) {
                const float f=fade(0.f,static_cast<float>(entryFadeMs),static_cast<float>(now-born));
                m.opacity*=.04f+.96f*f;
                // Soften the increase when a dimmer preview takes over.
                if (same) m.opacity=std::min(m.opacity,item.model.opacity+.065f);
            }
            const bool change=item.id && !item.matches(m,now);
            // Validate the new cylinder before retiring the previous size
            // in the same tick whenever the game's slot budget allows.
            const bool replace=sameGoal && change && used<maxUsed;
            if (change && !replace && (!same || (refreshed<signs && now>=retry))) {
                if (same && ++refreshed==signs) refreshFrom=1+i%(2*signs);
                release(hook,registry,item);
                released=true;
            }
            // Some builds defer removal. Only reclaim released capacity
            // after observing it in the live pool, never by assumption.
            if (!item.id && used>=maxUsed && released) {
                Registry current{gpsReader};
                if (current.open()) used=current.pool.used;
                released=false;
            }
            if ((!item.id || replace) && !fault && now>=retry && used<maxUsed) {
                Request request{0,m};
                U32 handle=hook.invoke(id::createMarker,reinterpret_cast<Addr>(&request.model));
                if (!handle || handle==0xffffffffu) {
                    if (!warned) hook.log("RouteGuide: _CREATE_MARKER refused the model. Retrying in 1 s.");
                    warned=true;
                    retry=now+1000;
                    if (replace) ++result.goals;
                    continue;
                }
                if (!registry.owned(handle,&m)) {
                    // This is the fresh return from the same native call, before
                    // yielding. Never retry into a mismatched pool or use it later.
                    hook.invoke(id::removeMarker,handle);
                    hook.log("RouteGuide: native marker identity mismatch. Stopped creating markers.");
                    fault=true;
                    clear(hook,gpsReader);
                    return {};
                }
                if (replace) {
                    release(hook,registry,item);
                    released=true;
                }
                item={handle,m,now+(m.name==arrow ? 45 : 0),born};
                ++used;
                warned=false;
            }
            if (item.id) {
                if (i==0) ++result.goals;
                else {
                    ++result.arrows;
                    if (i>signs) ++result.following;
                }
            }
        }
        return result;
    }
};
} // namespace guide::markers
