#pragma once
#include "windows.hpp"
#include "route.hpp"
#include <cstring>

namespace guide {
using Addr = std::uintptr_t;
static_assert(sizeof(Addr)==8);
constexpr U32 gameBuild = 1794606036, imageSize = 0x0b06d000;

// GTA VI 1.0.2.1, x64 only. See README for the two independent layout references.
namespace gps {
constexpr Addr managerRef = 0x7bc7e88, managerOffset = 0x7457d40;
constexpr Addr routes = 0x30, stride = 0x2fb90, size = 0x10, nodes = 0xa0;
constexpr Addr instructionCount = 0x84, instructions = 0x88;
constexpr Addr kind = 0x2f990, color = 0x2f9b0, shown = 0x2fa49, progress = 0x2fa7c;
constexpr Addr position = 0x2f9a0, destination = 0x2fa00;
constexpr Addr worldGroups=0x9e25070;
constexpr unsigned char coordinates = 1, blip = 4;
constexpr U32 waypointColor = 0x2799c363;
constexpr int slots = 4;
static_assert(nodes + Route::maxPoints*sizeof(Point) < kind && progress+4 <= stride);
}

inline bool plausible(Addr address, size_t bytes) {
    return address >= 0x10000 && address < 0x800000000000ULL &&
           bytes && bytes <= 0x800000000000ULL-address;
}

// Guard individual reads because the GPS worker can replace a buffer.
struct Memory {
    bool copy(Addr address, void* dest, size_t bytes) const {
        if (!plausible(address,bytes)) return false;
        __try {
            std::memcpy(dest,reinterpret_cast<const void*>(address),bytes);
            return true;
        } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }
};

struct Header {
    Addr row{}, table{};
    int slot{-1}, count{}, index{};
    U32 color{};
    unsigned char type{}, shown{};
    bool operator==(const Header&) const = default;
};

template<class Reader = Memory>
struct Gps {
    Addr base{};
    Reader memory{};

    template<class T> bool read(Addr address, T& value) const {
        return memory.copy(address,&value,sizeof(value));
    }
    // On this build the selected blip's live coordinates can be replaced
    // by the navigation point. Its authored icon is still in the world
    // group. Look up only the group already selected by the native.
    Point mapIcon(U32 key) const {
        struct Table { U32 count,pad; Addr data; };
        Table table{},check{};
        constexpr Addr stride=0xd10, entry=0xd0;
        if (!key || !read(base+gps::worldGroups,table) || !table.count || table.count>4096 ||
            (table.count&(table.count-1)) || (table.data&15) ||
            !plausible(table.data,stride*table.count)) return {};
        for (U32 k=0;k<std::min(16u,table.count);++k) {
            const auto group=table.data+stride*(((key>>7)+k)&(table.count-1));
            unsigned char tags[16]{};
            if (!read(group,tags)) return {};
            for (unsigned j=0;j<16;++j) {
                if (tags[j]!=(key&127u)) continue;
                const Addr row=group+16+j*entry;
                U32 id{},count{},flags{};
                Addr data{},points{},again{};
                Point p{};
                if (!read(row,id) || id!=key) continue;
                if (!read(row+0x18,flags) || (flags&5)!=1 ||
                    !read(row+8,data) || !plausible(data,0x38) || (data&7) ||
                    !read(data,id) || id!=key || !read(data+0x2c,count) || !count || count>128 ||
                    !read(data+0x30,points) || (points&7) || !plausible(points,32*count) ||
                    !read(points,p) || !p.place()) return {};
                if (!read(data+0x30,again) || again!=points || !read(row+8,again) || again!=data ||
                    !read(row,id) || id!=key || !read(base+gps::worldGroups,check) ||
                    check.count!=table.count || check.data!=table.data) return {};
                p.pad=0;
                return p;
            }
        }
        return {};
    }
    bool header(Header& out, bool* idle=nullptr) const {
        if (idle) *idle=false;
        Addr manager{}, table{};
        if (!read(base+gps::managerRef,manager)) return false;
        if (!manager) { if (idle) *idle=true; return false; }
        if (manager != base+gps::managerOffset || !read(manager+gps::routes,table)) return false;
        if (!table) { if (idle) *idle=true; return false; }
        if (!plausible(table,gps::slots*gps::stride) || (table & 7)) return false;
        // The first occupied slot owns navigation. Never promote a hidden
        // preview/trial route or draw a second set of signs during a race.
        for (int i=0; i<gps::slots; ++i) {
            Header h{table+gps::stride*i,table,i};
            if (!read(h.row+gps::kind,h.type)) return false;
            if (!h.type) continue;
            if ((h.type!=gps::coordinates && h.type!=gps::blip) ||
                !read(h.row+gps::shown,h.shown) || !h.shown ||
                !read(h.row+gps::size,h.count) || h.count<0 || h.count>Route::maxPoints ||
                !read(h.row+gps::progress,h.index) || !read(h.row+gps::color,h.color)) return false;
            out = h;
            return true;
        }
        if (idle) *idle=true;
        return false;
    }
    // The slot stores a destination separately from its road nodes. For
    // type 4 it owns a runtime blip reference (tag 2), not the shorter
    // temporary request structure. Type 2 *routes* instead follow entities.
    bool missionBlip(const Header& h, U32& handle) const {
        Addr ref{}, confirm{};
        unsigned char tag{};
        return h.slot>0 && h.type==gps::blip && read(h.row+gps::destination,ref) &&
            plausible(ref,0x20) && !(ref&7) && read(ref+8,tag) && tag==2 &&
            read(ref+0x18,handle) && handle && handle!=0xffffffffu &&
            read(h.row+gps::destination,confirm) && confirm==ref;
    }
    bool snapshot(const Header& h, Route& route) const {
        route.count = route.directionCount = 0;
        if (h.count<2 || h.count>Route::maxPoints || !h.shown ||
            (h.type!=gps::coordinates && h.type!=gps::blip)) return false;
        if (!memory.copy(h.row+gps::nodes,route.points.data(),h.count*sizeof(Point))) return false;
        int n{};
        Addr list{};
        if (read(h.row+gps::instructionCount,n) && n>0 && n<=static_cast<int>(route.directions.size()) &&
            read(h.row+gps::instructions,list) && plausible(list,n*sizeof(Direction)) &&
            memory.copy(list,route.directions.data(),n*sizeof(Direction))) {
            int after{};
            Addr again{};
            if (!read(h.row+gps::instructionCount,after) || after!=n ||
                !read(h.row+gps::instructions,again) || again!=list) return false;
            route.directionCount = n;
            for (int i=0; i<n; ++i) {
                const Direction& d = route.directions[i];
                if (d.index > static_cast<U32>(h.count) || d.kind>7 || d.side>2 ||
                    (i && d.index < route.directions[i-1].index)) {
                    route.directionCount = 0;
                    break;
                }
            }
        }
        Header check{};
        Point last{};
        if (!header(check) || check!=h ||
            !read(h.row+gps::nodes+(h.count-1)*sizeof(Point),last) ||
            std::memcmp(&last,&route.points[h.count-1],3*sizeof(float))) return false;
        route.slot = h.slot;
        route.colorName = h.color;
        route.playerAt = h.index;
        route.count = h.count;
        if (!route.measure()) { route.count = 0; return false; }
        return true;
    }
};
} // namespace guide
