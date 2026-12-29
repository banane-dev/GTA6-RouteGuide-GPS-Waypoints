#pragma once
#include "scene.hpp"
#include "settings.hpp"

namespace guide {
struct Row {
    markers::Bend bend{};
    markers::Survey survey{};
    Turn last{};
    Point exit{}, outgoing{}, gate{}, afterExit{};
    float opacity{};

    bool followsExit(const Route& route,float progress) const {
        const float end=std::min(route.total(),progress+last.span+50.f);
        for (float s=progress;s<end;s+=3.f)
            if (length(route.sample(s)-afterExit)<5.f) return true;
        return false;
    }

    // GTA consumes GPS nodes, then moves the start of the instruction
    // through the intersection. Its exit stays put as the span shrinks.
    bool tracks(const Route& route,const Turn& t) const {
        if (!t.side || last.side!=t.side) return false;
        if (route.directionCount && last.uTurn()!=t.uTurn()) return false;
        if (length(exit-route.sample(t.start+t.span))<6.f ||
            (length(last.pivot-t.pivot)<5.f && dot(last.approach,t.approach)>.75f)) return true;
        // Without instructions the geometric fallback can name an interior
        // node of the bend. Do not draw that node as a second row.
        return opacity && !route.directionCount && length(last.pivot-t.pivot)<last.span+5.f &&
            length(exit-t.pivot)<last.span+5.f && followsExit(route,t.start);
    }
    float update(const Hook& hook,const Route& route,const Turn& t,float alpha,U64 now,bool changed,float arrowSize) {
        if (!tracks(route,t)) {
            if (last.side) *this={};
            if (!t.side || alpha<=.005f) return 0;
        }
        // Anchor at preview range. The fade starts here, even with the
        // camera turned away. A shorter GPS snapshot cannot move the row.
        if (opacity>0) {
            opacity=std::max(opacity,alpha);
            return opacity;
        }
        if (alpha<=.005f) return 0;
        if (changed || !last.side || last.start!=t.start) {
            last=t;
            exit=route.sample(t.start+t.span);
            outgoing=markers::departure(route,t);
            bend=markers::follow(route,t,survey.measure(hook,route,t,now));
            // Scale the new row once, before obstacle probes. Keep the lower
            // edge at its original height, including along a raised U-turn.
            if (arrowSize!=1.f) {
                for (int i=0;i<bend.count;++i) {
                    auto& edge=bend.edge[i];
                    const float size=edge.size*arrowSize;
                    edge.position.z+=(size-edge.size)*.5f;
                    edge.size=size;
                }
            }
        }
        if (bend.count) {
            // Sparse instructions mark just the apex. Account for the
            // actual end of the arrow row along the departing road.
            const auto tail=bend.edge[bend.count-1].position;
            const float extra=std::clamp(dot(tail-exit,outgoing),t.span ? 0.f : 5.5f,14.f);
            gate=exit+outgoing*extra;
            afterExit=route.sample(last.start+last.span+extra+8.f);
            opacity=alpha;
        }
        return opacity;
    }

    // The GPS may already announce the following turn while the driver
    // is still crossing this junction. Keep the row until the vehicle
    // crosses its exit, provided the route still leads down the same road.
    float leaving(const Route& route,Point car) const {
        if (!opacity || route.count<2 || length(car-exit)>last.span+24.f ||
            length(car-last.pivot)>last.span+26.f) return 0;
        const float past=dot(car-gate,outgoing);
        if (past>=7.f) return 0;
        float progress{};
        if (!route.locate(car,progress) || !followsExit(route,progress)) return 0;
        return opacity*(1.f-fade(1.f,7.f,past));
    }
};

struct Runtime {
    Hook hook{};
    Settings settings{};
    Gps<> gps{};
    Route route{};
    Header current{};
    Point target{}, lastLocation{};
    U32 color{}, manual{}, story{};
    U64 refresh{}, nextReport{}, validUntil{};
    Mode mode{};
    int reportedSlot{-1}, reportedVisibility{-1};
    markers::Scene scene{};
    markers::BeaconAnchor anchor{};
    Row first{}, second{};
    Guide plan{};
    float previewSpeed{};
    U64 previousTick{};
    Cells walker{};
    U64 boardingUntil{};

    DWORD clear(DWORD delay) {
        scene.clear(hook,gps);
        anchor={};
        current={};
        first={};
        second={};
        plan={};
        previewSpeed=0;
        previousTick=0;
        walker={};
        boardingUntil=0;
        mode=Mode::inactive;
        refresh=validUntil=0;
        reportedSlot=-1;
        return delay;
    }
    markers::Result render(Point here,U64 now) {
        const auto want=markers::arrange(plan,here,first.bend,second.bend,anchor.offset,settings);
        Point camera{};
        if (want[0].name && hook.cameraAvailable &&
            length(want[0].position-here)>markers::drawDistance-100.f)
            camera=hook.invoke<Point>(id::cameraCoords);
        return scene.update(hook,gps,want,now,camera);
    }
    DWORD step(U64 now) {
        if (hook.build()!=gameBuild || reinterpret_cast<Addr>(hook.image())!=gps.base)
            return INFINITE;
        if (!scene.checked) {
            markers::Registry registry{gps};
            if (registry.open()) scene.initialise(hook,registry);
        }
        if (!settings.enabled || scene.fault) return clear(2000);
        const Viewer who = hook.viewer(now<boardingUntil ? walker : Cells{});
        if (!who.subject || (!who.road() && !settings.destination)) return clear(100);
        if (who.mode==Mode::foot) {
            walker=who.subject;
            boardingUntil=now+1500;
        }
        Header h{};
        const bool active = gps.header(h);
        // The game can hide or leave a stale driving route on dismount.
        // Only a live, personal map waypoint can bypass the route filter.
        // Mission locations still require a valid visible route and blip.
        if (!active || (!who.driving() && h.slot!=0 && hook.yes(id::waypoint))) {
            h={};
            h.slot=0;
            h.color=gps::waypointColor;
        }
        Point location{};
        if (!hook.location(gps,h,location)) return clear(80);
        Point here = hook.invoke<Point>(id::coords,who.subject.a,who.subject.b,0);
        if (!here.valid()) return clear(50);
        // The driving route can disappear before the personal map pin.
        // Check arrival even during a GPS rebuild, before reading road nodes.
        if (h.slot==0 && settings.destination && settings.clearWaypoint && hook.waypointOffAvailable &&
            hook.atWaypoint(here,location,who) && (who.driving() ||
            (who.mode==Mode::foot && hook.yes(id::onFoot,who.subject.a,who.subject.b)))) {
            // A fresh pin may have replaced this one during the position query.
            Point confirmed{};
            if (!hook.location(gps,h,confirmed) ||
                std::memcmp(&location,&confirmed,3*sizeof(float))!=0) return clear(0);
            hook.invoke(id::waypointOff);
            const bool pending=hook.yes(id::waypoint);
            hook.log(pending ? "RouteGuide: personal waypoint removal requested, awaiting game update."
                             : "RouteGuide: arrived, personal waypoint cleared by SET_WAYPOINT_OFF.");
            return clear(pending ? 500 : 0);
        }
        const bool changed=now>=refresh || h!=current || mode!=who.mode ||
            std::memcmp(&location,&lastLocation,sizeof(float)*3)!=0;
        if (changed) {
            const bool sameTrip=active && mode==who.mode && who.road() && current.slot==h.slot &&
                (!h.slot || h.type==current.type) && length(lastLocation-location)<2.f;
            if (!sameTrip) {
                first={};
                second={};
                validUntil=0;
            }
            route.count=route.directionCount=0;
            route.slot=h.slot;
            route.colorName=h.color;
            const bool hasNodes=who.road() && active && h.count>=2;
            if (hasNodes && gps.snapshot(h,route)) {
                validUntil=now+350;
            } else if (sameTrip && now<validUntil && (first.opacity || second.opacity)) {
                // A GPS buffer can be empty or replaced during a read.
                // The driver, visible route and fixed target were rechecked
                // above. Keep the last bends, but still fade nearby arrows
                // as the vehicle moves during the 350 ms grace period.
                refresh=0;
                render(here,now);
                return 0;
            } else if (hasNodes) {
                if (h.slot!=0) return clear(0);
                // The live pin was checked above. A route arriving in
                // pieces may delay arrows, but must not remove that pin.
                route.count=route.directionCount=0;
            }
            const bool keepHeight=h.slot==0 && current.slot==0 && (mode==who.mode || !who.driving());
            target=hook.grounded(location,route,here,keepHeight ? target : Point{},who);
            color=h.slot ? story : manual;
            if (settings.mapColor && h.color && (!hook.colorAvailable || hook.rgb(h.color)))
                color=h.color;
            lastLocation=location;
            current=h;
            refresh=now+70;
        }
        float speed = who.road() ? hook.invoke<float>(id::speed,who.subject.a,who.subject.b) : 0.f;
        if (!(speed>=0 && speed<250)) speed = 0;
        // Extend immediately under acceleration. Ease back under braking
        // so the preview does not blink out at the approach to a junction.
        if (previousTick && mode==who.mode && who.road())
            speed=std::max(speed,previewSpeed-.0025f*static_cast<float>(now-previousTick));
        previewSpeed=speed;
        previousTick=now;
        const float trackedRange=first.opacity || second.opacity ? 700.f : 0.f;
        plan=route.plan(here,speed,target,color,settings,who.road(),trackedRange);
        const bool same=first.tracks(route,plan.turn);
        const float leaving=same ? 0.f : first.leaving(route,here);
        if (leaving>.005f) {
            if (settings.secondTurn) {
                plan.second=plan.turn;
                plan.secondAlpha=.65f*plan.turnAlpha;
            }
            plan.turn=first.last;
            plan.turnAlpha=leaving;
        } else {
            if (!same && second.tracks(route,plan.turn)) {
                std::swap(first,second);
                scene.promote();
            }
            plan.turnAlpha=first.update(hook,route,plan.turn,plan.turnAlpha,now,changed,settings.arrowSize);
        }
        if (!route.directionCount && first.tracks(route,plan.second)) plan.second={};
        plan.secondAlpha=second.update(hook,route,plan.second,plan.secondAlpha,now,changed,settings.arrowSize);
        if (h.slot) anchor={}; // Story markers already carry the destination coordinates.
        else if (plan.pinAlpha>0.f) anchor.align(hook,target,here);
        int probeBudget=12;
        markers::fit(first.bend,hook,here,who.subject,probeBudget);
        markers::fit(second.bend,hook,here,who.subject,probeBudget);
        auto result=render(here,now);
        int visibility=(result.goals*64+result.arrows)*64+result.following+(leaving>.005f ? 32 : 0);
        if (reportedSlot!=route.slot || who.mode!=mode || (visibility!=reportedVisibility && now>=nextReport)) {
            char text[416];
            const auto edges=plan.turn.side ? first.survey.edges : markers::RoadEdges{};
            const auto& beam=scene.items[0].model;
            std::snprintf(text,sizeof(text),"RouteGuide: %s route, slot %d, %d points, colour %08X, %s, goal=%s (%d), native arrows=%d. Road edges %.1f/%.1f/%.1f m, planned %d+%d, preview=%d, range=%.0f m, %s, %s, joined=%d, checked=%d, adjusted=%d, beacon %.2f x %.2f m, level %+.2f m, centre shift %.2f m, alpha %.3f.",
                route.slot ? "story" : "waypoint",route.slot,route.count,color,
                who.name(),
                result.goals ? "created" : result.requested ? "pending" : "hidden",
                result.goals,result.arrows,edges.outside,edges.inside,edges.departure,
                first.bend.count,second.bend.count,result.following,lookAhead(speed,settings.previewDistance),
                leaving>.005f ? "holding exit" : first.opacity ? "anchored" : "waiting",
                first.bend.uTurn ? (first.last.side<0 ? "U-turn left" : "U-turn right") :
                    first.bend.tight ? "narrow" : first.bend.ramp ? "ramp" : "standard",
                int(first.last.joined),first.bend.checked,first.bend.adjusted,
                beam.scale.x,beam.scale.z,target.z-location.z,length(anchor.offset),beam.opacity);
            hook.log(text);
            reportedSlot=route.slot;
            reportedVisibility=visibility;
            nextReport=now+1000;
        }
        mode=who.mode;
        return 0;
    }
    bool start() {
        settings=settingsFor(hook.dll);
        gps.base=reinterpret_cast<Addr>(hook.image());
        if (!hook.supported(gps.base)) return false;
        if (!settings.enabled || (!settings.turns && !settings.destination) || settings.opacity<=0) {
            hook.log("RouteGuide: disabled in RouteGuide.ini.");
            settings.enabled=false;
            return true; // Allow cleanup on the first script tick after a reload.
        }
        manual=hook.nearest(settings.waypoint,0x50eebe42);
        story=hook.nearest(settings.mission,0x2601bee4);
        char text[144];
        std::snprintf(text,sizeof(text),"RouteGuide 1.0: native markers on foot and in driven vehicles, opacity %.0f%%.",
                      settings.opacity*100);
        hook.log(text);
        return true;
    }
};
} // namespace guide
