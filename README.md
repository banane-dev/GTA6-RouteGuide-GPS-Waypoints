# RouteGuide · GTA VI In-World GPS & Waypoints

[**Download v1.0.1 (ZIP)**](https://github.com/banane-dev/GTA6-RouteGuide-GPS-Waypoints/releases/download/v1.0.1/RouteGuide-1.0.1-VODKA.zip) · [ASI only](https://github.com/banane-dev/GTA6-RouteGuide-GPS-Waypoints/releases/download/v1.0.1/RouteGuide.asi) · [RouteGuide.ini](https://github.com/banane-dev/GTA6-RouteGuide-GPS-Waypoints/releases/download/v1.0.1/RouteGuide.ini) · [Release notes](https://github.com/banane-dev/GTA6-RouteGuide-GPS-Waypoints/releases/tag/v1.0.1)

[Install v1.0.1](#install-v101) · [In-game screenshots](#in-game-screenshots) · [Settings](#settings) · [Deutsch](docs/Deutsch.md) · [Français](docs/Francais.md)

![Turn arrows at an intersection and the waypoint beacon in Stockyard](assets/RouteGuide-Cover.jpg)

*The arrows and beacon follow your in-game GPS color by default. The cover and guide use gameplay screenshots and AI-generated icons.*

**Set a waypoint on the map and watch the next junction.** RouteGuide puts GTA VI’s own race arrows along the outside of the turn. A translucent column marks your destination and narrows as you approach. Park around the corner and you can follow the same beacon on foot.

This is a single-player GPS mod for **GTA 6 Story Mode**. The game still chooses the route. Use the usual map controls to set, move or remove your waypoint. There’s no extra menu or hotkey.

You can show just one turn, change the marker colors or keep your waypoint when you arrive. [RouteGuide.ini](src/RouteGuide.ini) explains all 13 options.

## In-game screenshots

![Translucent turquoise arrows pointing right along a junction, with the destination visible beyond the turn](assets/screenshots/RouteGuide-Turn-Arrows.jpg)

**Turning right.** The chevrons mark the junction. The beacon is visible down the side street, with 233 ft shown on the HUD.

![Turquoise destination beacon ahead on a street in Stockyard, matching the GPS route on the minimap](assets/screenshots/RouteGuide-Destination-Beacon.jpg)

**Approaching the waypoint.** The beacon matches the turquoise route in Stockyard. The HUD reads 434 ft.

These are gameplay captures. RouteGuide adds the in-world chevrons and column. The minimap, distance labels, turn panel and speedometer are separate HUD elements.

## Install v1.0.1

**GTA VI Story Mode 1.0.2.1** on Windows x64 (build 1794606036). Single-player only. Use one ViceHook provider.

1. Close the game and extract the ZIP.
2. Copy `RouteGuide.asi` and `RouteGuide.ini` together into **one** folder.
   - **VISE with its ViceHook bridge** — use `plugins` beside the runner EXE. This includes VODKA Continued with VISE. LarpMoreBetter usually uses `bin\plugins`.
   - **Standalone ViceHook** on VODKA, larp or another compatible runner — enable native mods and use the active `mods` folder containing `ViceHook.dll`.
3. Keep your existing INI when updating. Restart the game and load Story Mode. Set a waypoint beyond a turn. Disable “Route in world” in DriveHUD or set `arrows=0` in x3gps.ini if arrows appear twice.

**Load error 1114 or 126?** Check that the selected loader provides ViceHook and that there is only one copy of this ASI. Check `Vise.log` for VISE or `ViceHook.log` for standalone ViceHook after restarting.

**Already configured?** Replace just `RouteGuide.asi` to keep your settings. Older INIs still work. Missing keys use the defaults. The standalone ASI is identical to the one in the ZIP and runs without creating an INI.

## What you see

| How you travel | Turn arrows | Destination beacon |
| --- | --- | --- |
| Driving a car or riding a motorcycle, bicycle or quad | Up to two turns on a visible road route | Yes |
| Walking | None | Yes, even with no road route to a personal pin |
| Operating a boat, jet ski, plane, helicopter, train or other vehicle | None | Yes, when the game confirms you’re in control |
| Riding as a passenger | None | None |

- **Junctions and exits.** The next turn appears more clearly than the one after it. By default, preview distance grows from 180 m at a stop to about 402 m at 100 km/h, capped at 700 m. U-turns get a single rising arc. Individual arrows fade between 20 m and 5 m away.
- **Arrival.** The beacon fades as you approach. With `ShowDestination=1` and `ClearWaypointOnArrival=1`, RouteGuide also asks the game to clear your personal waypoint within 7 m horizontally and 3 m vertically. Aircraft must land first. If it can’t confirm the height or the pin has moved, it leaves the waypoint alone.
- **Missions.** Visible GPS routes to fixed coordinates or confirmed location icons can show guidance. People, vehicle targets, hidden routes and race courses are excluded. The game controls mission objectives and their completion.

[Turn arrows and destination beacon · Quick guide](assets/RouteGuide-Guide.jpg)

## Settings

Close the game and back up `RouteGuide.ini`. Edit the values after `=` in the existing `[RouteGuide]` section, save the file and restart the game. Keep one entry per setting. The [supplied INI](src/RouteGuide.ini) lists the defaults, allowed ranges and examples in English. Its last section compares subtle and high-visibility settings.

For **smaller arrows and a slimmer column**, try `ArrowSizePercent=75` and `BeaconWidthPercent=60`. For **one turn at a time**, set `ShowSecondTurn=0`. Set `UseMapColor=0` to use your own waypoint and mission colors.

## Troubleshooting and limits

- **No markers?** After loading a save, check `Vise.log` or `ViceHook.log` for `RouteGuide 1.0.1` and `native race chevron and cylinder available`. Try a personal pin at least 30 m away while on foot. With the defaults, `foot, goal=created (1), native arrows=0` is expected. Counts include off-camera markers.
- **Beacon but no arrows?** Check the driver’s seat, the GPS road line and the distance to the next turn. Sparse GPS data can miss a turn or mark a bend. A character switch or an inactive gameplay camera can hide guidance.
- **Gaps or overlaps?** The mod can move or skip arrows near obstacles and reserves 16 of the 64 marker slots for the game. Late-loading objects and missing road edges can still cause overlaps. Scenery and weather affect visibility. A distant beacon can appear in front of scenery.
- **To uninstall**, close the game and remove only `RouteGuide.asi` and `RouteGuide.ini`. Restore any navigation settings you changed in other mods.

## Build and verification

Run `build.cmd` from a source checkout with Visual Studio 2022 C++ Build Tools, MSVC x64 and the Windows SDK installed. It builds the ASI, runs the offline tests and writes the two install files to `dist\mods`. Keep `build\mock` out of the game. Its `ViceHook.dll` is a test adapter.

## Credits and notices

- [ViceHook SDK](https://github.com/0x000NULL/vicehook) for the native interface. Selected [ScriptHook VI NativeDB](https://github.com/modpapi/scripthook-vi) identifiers and signatures were adapted via ViceHook to the C++ wrapper under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- [Kerosene](https://kerosene.gg/research/vehicles/spawning/) for 64-bit vehicle model keys and [SixM](https://docs.sixm.cc/dev/races) for native marker requests, removal and model keys.
- [DriveHUD 2.1.2](https://github.com/evaildev/DriveHUD/blob/v2.1.2/evail/crates/zrox-layout/src/game.rs) and [x3GPS](https://github.com/Alexr03/x3GPS/blob/f45f4425a191f496b93df45519e0fe1280a1c140/docs/gps-notes.md) for GPS field layouts. [x3GPS](https://github.com/Alexr03/x3GPS) and [Route Arrows](https://github.com/SpysyWeeb/route-arrows) for palette identifiers. [GPS HUD](https://github.com/garuspl/gta6-gps-hud) for turn directions.

Independent single-player mod by **banane-dev**. See [third-party notices](NOTICES.txt). The download includes no game assets, launcher, loader or third-party mods.
