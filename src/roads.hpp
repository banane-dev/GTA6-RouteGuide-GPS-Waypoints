#pragma once
#include "vice.hpp"

namespace guide::markers {
struct RoadEdges {
    float outside{}, inside{}, departure{};
    bool complete() const { return outside && inside && departure; }
    bool narrow(const Turn& t) const {
        if (t.kind==3 || t.joined) return false;
        // A short GPS corner with no mapped road beyond it often leads
        // into a yard. The usual boulevard offset would land inside a wall.
        return (!departure && t.span>0 && t.span<=24.f) ||
            (outside && inside && outside+inside<=7.f && departure<=3.5f);
    }
};

inline Point departure(const Route& route,const Turn& t) {
    const float s=t.start+t.span;
    Point direction=horizontal(route.sample(s+12)-route.sample(s));
    if (dot(direction,direction)<.9f)
        direction=horizontal(route.sample(s)-route.sample(s-6));
    return direction;
}

// Sample across the street away from the intersection, where crossing lanes
// would make a lateral scan run off down the other road. Ignore a single
// narrow gap (e.g. paint island) and refine the first sustained boundary.
inline float boundary(const Hook& hook,Point origin,Point outward) {
    if (!hook.onRoad(origin)) return 0;
    float last=0;
    for (float distance=2;distance<=36;distance+=2) {
        if (hook.onRoad(origin+outward*distance)) { last=distance; continue; }
        if (distance-last<3.9f) continue;
        float hi=last+2;
        for (int i=0;i<3;++i) {
            float mid=(last+hi)*.5f;
            if (hook.onRoad(origin+outward*mid)) last=mid;
            else hi=mid;
        }
        return hi>=1.25f ? hi : 0;
    }
    return 0;
}

struct Survey {
    Point origin{}, exit{}, forward{}, out{};
    float side{};
    U64 next{};
    RoadEdges edges{};
    RoadEdges measure(const Hook& hook,const Route& route,const Turn& t,U64 now) {
        if (!hook.roadsAvailable || !t.side) return {};
        const Point destination=route.sample(t.start+t.span);
        const Point heading=departure(route,t);
        if (side==t.side && now<next && length(t.pivot-origin)<2 && length(destination-exit)<2 &&
            dot(t.approach,forward)>.985f && dot(heading,out)>.985f) return edges;

        origin=t.pivot;
        exit=destination;
        forward=t.approach;
        out=heading;
        side=t.side;
        edges={};
        const Point inner=forward.right()*side;
        const Point outside=out.right()*(-side);
        // The script may already have discarded the incoming GPS nodes.
        // Extrapolate the last few metres rather than sampling the junction.
        for (float setback : {13.f,23.f}) {
            const Point in=origin-forward*setback;
            const Point away=exit+out*setback;
            if (!edges.outside) edges.outside=boundary(hook,in,inner*(-1.f));
            if (!edges.inside) edges.inside=boundary(hook,in,inner);
            if (!edges.departure) edges.departure=boundary(hook,away,outside);
            if (edges.complete()) break;
        }
        // Keep a successful survey while waiting at the lights. Retry missing
        // road data as the game streams in the junction.
        next=now+(edges.complete()?4000:750);
        return edges;
    }
};

// For a junction, intersect the outside shoulders of both roads. A rounded
// corner between them leaves all incoming lanes open and spans the whole
// approach. U-turns get their own arc before the corner calculation.
struct Corner {
    Point start{},end{},startControl{},endControl{};
    bool enabled{},ramp{};
    Corner(const Route& route,const Turn& turn,const RoadEdges& roads,float first,float last) {
        const Point in=turn.approach, out=departure(route,turn);
        const Point across=in.right()*turn.side;
        const float cosine=dot(in,out), sine=dot(across,out);
        const bool tight=roads.narrow(turn);
        // An almost parallel offramp needs a transverse row across the
        // through lanes, ending at the split. Parallel offsets would
        // instead run down a single lane for the entire instruction.
        if (!tight && cosine>.76f && sine>-.12f &&
            (turn.kind==3 || turn.joined || (turn.kind && sine<.59f && turn.start>0))) {
            const float outer=roads.outside ? roads.outside : 10.f;
            const float inner=roads.inside ? roads.inside : 3.5f;
            const float width=outer+inner;
            const float lead=std::clamp(width*.38f,2.f,8.f);
            const Point split=turn.pivot+in*std::clamp(turn.span*.20f,0.f,7.f);
            start=split-across*(outer-.15f);
            end=split+across*(inner-.15f)+in*lead;
            startControl=start+across*(width*.38f);
            endControl=end-across*(width*.24f)-in*(lead*.56f);
            enabled=ramp=true;
            return;
        }
        if (sine<.59f || (!roads.outside && !roads.departure && turn.span<6)) return;
        const float estimate=tight ? 1.65f : std::clamp(5.f+turn.span*.19f,6.f,14.f);
        const float outer=roads.outside ? roads.outside : estimate;
        const float beyond=tight ? std::min(1.65f,roads.departure ? roads.departure : estimate) :
            (roads.departure ? roads.departure : estimate);
        const float opposite=roads.inside ? roads.inside : estimate;
        // Put the first centre just inside the curb. Extend the far end
        // past the opposite edge even when a short GPS bend ends early.
        start=route.sample(first)-across*(outer-.25f);
        end=route.sample(last)-out.right()*(turn.side*(beyond-.25f));
        const float extension=(opposite+(tight ? .4f : 1.6f)-dot(end-turn.pivot,across))/sine;
        end=end+out*std::clamp(extension,0.f,26.f);
        const Point chord=end-start;
        const float runOut=dot(chord,across)/sine;
        float runIn=dot(chord,in)-cosine*runOut;
        if (turn.joined && runIn>18.f) {
            start=start+in*(runIn-18.f);
            runIn=18.f;
        }
        if (runIn<3.f || runOut<3.f || runIn>80.f || runOut>80.f) return;
        startControl=start+in*(runIn*.72f);
        endControl=end-out*(runOut*.72f);
        enabled=true;
    }
    Point point(float t) const {
        const float v=1-t;
        return start*(v*v*v)+startControl*(3*v*v*t)+endControl*(3*v*t*t)+end*(t*t*t);
    }
    Point tangent(float t) const {
        const float v=1-t;
        return horizontal((startControl-start)*(v*v)+(endControl-startControl)*(2*v*t)+(end-endControl)*(t*t));
    }
};
} // namespace guide::markers
