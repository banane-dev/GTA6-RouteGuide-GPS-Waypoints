#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace guide {
using U32 = std::uint32_t;
using U64 = std::uint64_t;
constexpr float arrivalDistance=7.f;

struct Settings {
    bool enabled = true, turns = true, destination = true, mapColor = true;
    float opacity = .42f;
    U32 waypoint = 0xc36bff, mission = 0x41b4ff;
    bool secondTurn = true, clearWaypoint = true;
    float arrowSize = 1.f, previewDistance = 1.f;
    float beaconWidth = 1.f, beaconOpacity = .62f;
};

struct Point {
    float x{}, y{}, z{}, pad{};
    Point operator+(Point b) const { return {x+b.x, y+b.y, z+b.z}; }
    Point operator-(Point b) const { return {x-b.x, y-b.y, z-b.z}; }
    Point operator*(float s) const { return {x*s, y*s, z*s}; }
    Point right() const { return {y,-x,0}; }
    bool valid() const {
        return std::abs(x) < 50000 && std::abs(y) < 50000 && std::abs(z) < 5000;
    }
    bool place() const { return valid() && (x!=0 || y!=0 || z!=0); }
};
inline float dot(Point a, Point b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
inline float length(Point p) { return std::sqrt(dot(p,p)); }
inline Point horizontal(Point p) {
    p.z = 0;
    float n = length(p);
    return n > .01f ? p*(1.f/n) : Point{};
}
inline float fade(float a, float b, float t) {
    float u = std::clamp((t-a)/(b-a), 0.f, 1.f);
    return u*u*(3.f-2.f*u);
}

struct Direction { U32 index, span, kind, side; };
static_assert(sizeof(Point)==16 && sizeof(Direction)==16);
struct Turn {
    Point pivot, approach;
    float side{}, ahead{}; // +1 right, -1 left, 0 none
    float start{}, span{}; // distances along the GPS polyline, metres
    U32 kind{}; // 3 = keep, 6 = U-turn
    bool joined{};
    bool uTurn() const { return kind==6; }
};
struct Guide {
    Point target;
    Turn turn;
    float pinAlpha{}, turnAlpha{};
    U32 color{};
    Turn second{};
    float secondAlpha{};
};

// Vehicle speed is in m/s. Keep a useful preview even at a red light.
inline float lookAhead(float speed, float scale=1.f) {
    return std::min(700.f,(180.f+8.f*std::max(0.f,speed))*scale);
}

// A frame uses a private snapshot. No pointers into the game survive a read.
struct Route {
    static constexpr int maxPoints = 2559;
    std::array<Point,maxPoints> points{};
    std::array<float,maxPoints> at{};
    std::array<Direction,64> directions{};
    int count{}, playerAt{-1}, directionCount{}, slot{-1};
    U32 colorName{};

    float total() const { return at[count-1]; }
    bool measure() {
        if (count < 2 || count > maxPoints || !points[0].valid()) return false;
        at[0] = 0;
        for (int i=1; i<count; ++i) {
            if (!points[i].valid()) return false;
            at[i] = at[i-1] + length(points[i]-points[i-1]);
        }
        return total() > 2.f;
    }
    Point sample(float s) const {
        if (s <= 0) return points[0];
        if (s >= total()) return points[count-1];
        const auto first = at.begin();
        const int i = static_cast<int>(std::upper_bound(first, first+count, s)-first);
        const float u = (s-at[i-1])/(at[i]-at[i-1]);
        return points[i-1] + (points[i]-points[i-1])*u;
    }
    // Restrict the search near the game's progress index at bridges and crossings.
    bool locate(Point car, float& progress) const {
        if (!car.valid()) return false;
        const bool indexed = playerAt >= 0 && playerAt < count;
        const int lo = indexed ? std::max(0,playerAt-8) : 0;
        const int hi = indexed ? std::min(count-1,playerAt+12) : count-1;
        float best = 32.f*32.f;
        bool found = false;
        for (int i=lo; i<hi; ++i) {
            Point line = points[i+1]-points[i];
            const float size2 = dot(line,line);
            if (size2 < .0001f) continue;
            Point offset = car-points[i];
            float t = std::clamp(dot(offset,line)/size2,0.f,1.f);
            Point delta = offset - line*t;
            float d = dot(delta,delta);
            if (d < best && std::abs(delta.z)<=6.f) {
                best = d;
                progress = at[i]+(at[i+1]-at[i])*t;
                found = true;
            }
        }
        return found;
    }

    Turn instruction(float here, float reach, float skipThrough) const {
        const float end = std::min(here+reach, total()-12.f);
        if (end <= here) return {};
        // A signed instruction also catches a shallow slip road. Never turn
        // a straight or arrival instruction into a bend on a winding road.
        for (int j=0; j<directionCount; ++j) {
            const auto& d = directions[j];
            if (d.index >= static_cast<U32>(count) || d.kind < 2 || d.kind > 6 ||
                (d.side != 1 && d.side != 2)) continue;
            float s = at[d.index];
            if (s > end || s <= skipThrough) continue;
            // A manoeuvre can start well before the apex. A span of two
            // covers both edges, including the exit at index + 2.
            float span=0;
            if (d.span && d.span < static_cast<U32>(count)-d.index) {
                const float distance=at[d.index+d.span]-s;
                if (distance>=(d.kind==6 ? 1.f : 6.f) && distance<=85.f && s+distance<total()-2.f)
                    span=distance;
            }
            if (s+span <= here+.01f) continue;
            Point approach = horizontal(points[d.index]-sample(s-14.f));
            if (dot(approach,approach)<.9f && span) {
                approach=horizontal(sample(s+std::min(span,6.f))-points[d.index]);
                // Reloading at the apex can leave just the departing
                // segment. Do not bend another 90 degrees into a wall.
                const auto out=horizontal(sample(s+span+9.f)-sample(s+span));
                // With a trimmed U-turn the first segment can point across
                // the median. Recover the inbound lane from the return lane.
                if (d.kind==6 && dot(out,out)>.9f) approach=out*(-1.f);
                if (d.kind==2 && dot(approach,out)>.80f)
                    approach=out.right()*(d.side==1 ? -1.f : 1.f);
            }
            if (dot(approach,approach) > .9f)
                return {points[d.index],approach,d.side == 1 ? 1.f : -1.f,s-here,s,span,d.kind};
        }
        if (directionCount) return {};

        // Some story routes only provide nodes. Find the apex of the first
        // localised change of heading, ignoring duplicate nodes and slight bends.
        Turn result{};
        float strongest = .765f; // cos(40 degrees)
        float until = end;
        for (int i=1; i<count-1 && at[i]<=until; ++i) {
            float s = at[i];
            if (s <= here || s < 3.f || s <= skipThrough) continue;
            Point before = horizontal(points[i]-sample(s-13.f));
            Point after = horizontal(sample(s+13.f)-points[i]);
            float cosine = dot(before,after);
            float side = dot(before.right(),after);
            if (cosine >= strongest || std::abs(side) < .15f) continue;
            if (!result.side) until = std::min(end,s+14.f);
            strongest = cosine;
            result = {points[i],before,side > 0 ? 1.f : -1.f,s-here,s,0};
        }
        return result;
    }

    Turn next(float here,float reach,float skipThrough=-1.f) const {
        Turn t=instruction(here,reach,skipThrough);
        if (!directionCount || !t.side || t.uTurn()) return t;
        // A fork can have a "keep right" and then "turn right" for the
        // same slip road. Find the end even beyond the preview boundary,
        // before any signs are anchored. Preserve distinct corners.
        for (int i=0;i<2;++i) {
            const float edge=t.start+t.span;
            const auto part=instruction(here,edge-here+46.f,t.start+std::max(3.f,t.span-.5f));
            if (part.side!=t.side || part.uTurn()) break;
            const float span=part.start+(part.span ? part.span : 5.5f)-t.start;
            const bool fork=t.kind==3 || part.kind==3;
            if (span>100.f || part.start-edge>(fork ? 45.f : 12.f) ||
                dot(t.approach,part.approach)<(fork ? .54f : .76f)) break;
            // A short second segment must still lead in the same direction.
            const auto out=horizontal(sample(t.start+span+10.f)-sample(t.start+span));
            if (dot(t.approach.right(),out)*t.side<-.08f || dot(t.approach,out)<-.60f) break;
            t.span=span;
            t.joined=true;
        }
        return t;
    }

    Guide plan(Point car, float speed, Point target, U32 colorKey, const Settings& cfg,
               bool driving=true, float trackedRange=0.f) const {
        float here{};
        if (!cfg.enabled || !car.valid() || !target.place()) return {};
        const float distance = length(target-car);
        Guide g{target,{},0,0,colorKey};
        if (cfg.destination) {
            // Let people at the destination show through the beam. Ease
            // into half opacity by 80 m, then fade out on final approach.
            const float approach=.5f+.5f*fade(80.f,120.f,distance);
            g.pinAlpha = cfg.opacity*approach*fade(arrivalDistance,30.f,distance);
        }
        if (cfg.turns && driving && count>=2 && locate(car,here)) {
            const float reach=lookAhead(speed,cfg.previewDistance);
            // Look up previously anchored turns even if braking has shortened
            // the display range. Only new rows use the lower visibility bound.
            const float search=std::max(reach,trackedRange);
            const auto strength=[&](const Turn& t) {
                return cfg.opacity*(1.f-fade(.72f*reach,reach,t.ahead));
            };
            g.turn = next(here,search);
            if (g.turn.side) {
                g.turnAlpha=strength(g.turn);
                if (!cfg.secondTurn) return g;
                // Skip the rest of the same manoeuvre. A new signed turn
                // can start exactly where the previous GPS span ends.
                const float skip=directionCount ? std::max(3.f,g.turn.span-.5f) : 14.f;
                g.second=next(here,search,g.turn.start+skip);
                if (g.second.side) g.secondAlpha=.65f*strength(g.second);
            }
        }
        return g;
    }
};
} // namespace guide
