#pragma once
#include "windows.hpp"
#include "route.hpp"
#include <cwchar>
#include <iterator>

namespace guide {
inline Settings readSettings(const wchar_t* file) {
    Settings cfg;
    const auto number = [file](const wchar_t* key, int fallback, int limit, int minimum=0) {
        wchar_t value[32]{};
        const auto n = GetPrivateProfileStringW(L"RouteGuide",key,L"",value,32,file);
        if (!n || n>=31) return fallback;
        wchar_t* end{};
        long parsed = std::wcstol(value,&end,10);
        return end==value || *end || parsed<minimum || parsed>limit ? fallback : static_cast<int>(parsed);
    };
    const auto rgb = [file](const wchar_t* key,U32 fallback) {
        wchar_t value[16]{};
        if (GetPrivateProfileStringW(L"RouteGuide",key,L"",value,16,file)!=6 ||
            std::wcsspn(value,L"0123456789ABCDEFabcdef")!=6) return fallback;
        return static_cast<U32>(std::wcstoul(value,nullptr,16));
    };
    cfg.enabled = number(L"Enabled",1,1)!=0;
    cfg.turns = number(L"ShowTurns",1,1)!=0;
    cfg.secondTurn = number(L"ShowSecondTurn",1,1)!=0;
    cfg.arrowSize = static_cast<float>(number(L"ArrowSizePercent",100,125,50))/100.f;
    cfg.previewDistance = static_cast<float>(number(L"PreviewDistancePercent",100,150,50))/100.f;
    cfg.destination = number(L"ShowDestination",1,1)!=0;
    cfg.clearWaypoint = number(L"ClearWaypointOnArrival",1,1)!=0;
    cfg.beaconWidth = static_cast<float>(number(L"BeaconWidthPercent",100,200,25))/100.f;
    cfg.beaconOpacity = static_cast<float>(number(L"BeaconOpacityPercent",62,100,1))/100.f;
    cfg.mapColor = number(L"UseMapColor",1,1)!=0;
    cfg.opacity = static_cast<float>(number(L"OpacityPercent",42,100))*.01f;
    cfg.waypoint = rgb(L"WaypointColor",cfg.waypoint);
    cfg.mission = rgb(L"MissionColor",cfg.mission);
    return cfg;
}

inline Settings settingsFor(HMODULE hook) {
    // ViceHook may actually load the ASI from a temporary copy. Its own
    // loaded DLL is in the real mods folder, next to the user's INI.
    wchar_t file[1024]{};
    DWORD n = GetModuleFileNameW(hook,file,static_cast<DWORD>(std::size(file)));
    if (!n || n>=std::size(file)) return {};
    auto* name = std::wcsrchr(file,L'\\');
    if (!name || wcscpy_s(name+1,std::size(file)-static_cast<size_t>(name+1-file),L"RouteGuide.ini")) return {};
    return readSettings(file);
}
} // namespace guide
