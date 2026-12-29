# RouteGuide · GPS-Pfeile und Wegpunkte für GTA VI

[**Version 1.0.1 herunterladen (ZIP)**](https://github.com/banane-dev/GTA6-RouteGuide-GPS-Waypoints/releases/download/v1.0.1/RouteGuide-1.0.1-VODKA.zip) · [Nur ASI](https://github.com/banane-dev/GTA6-RouteGuide-GPS-Waypoints/releases/download/v1.0.1/RouteGuide.asi) · [RouteGuide.ini](https://github.com/banane-dev/GTA6-RouteGuide-GPS-Waypoints/releases/download/v1.0.1/RouteGuide.ini) · [Versionshinweise](https://github.com/banane-dev/GTA6-RouteGuide-GPS-Waypoints/releases/tag/v1.0.1)

[English](../README.md) · [Français](Francais.md) · [Einstellungen](#einstellungen)

**Setz auf der Karte wie gewohnt einen Wegpunkt.** RouteGuide zeigt dir direkt an der Kreuzung mit den Rennpfeilen aus GTA VI, wo du abbiegen musst. Eine durchscheinende Lichtsäule markiert das Ziel. Wenn du um die Ecke parkst, kannst du ihr zu Fuß weiter folgen. Die Route berechnet das Spiel. Du brauchst weder ein zusätzliches Menü noch eine neue Taste.

## Installation

**GTA VI Story-Modus 1.0.2.1** für Windows x64 (Build 1794606036). Nur Einzelspieler. Verwende genau eine ViceHook-Variante.

1. Schließe das Spiel und entpacke die ZIP-Datei.
2. Kopiere `RouteGuide.asi` und `RouteGuide.ini` zusammen in **einen** Ordner.
   - **VISE mit ViceHook-Brücke** — nutze `plugins` neben der EXE des Runners. Das gilt auch für VODKA Continued mit VISE. Bei LarpMoreBetter ist es meist `bin\plugins`.
   - **Eigenständiges ViceHook** bei VODKA, larp oder einem kompatiblen Runner — aktiviere native Mods und nutze den aktiven `mods`-Ordner mit `ViceHook.dll`.
3. Behalte beim Update deine INI. Starte das Spiel neu und lade den Story-Modus. Setze ein Ziel hinter einer Abzweigung. Bei doppelten Pfeilen schalte „Route in world“ in DriveHUD aus oder setze `arrows=0` in x3gps.ini.

**Ladefehler 1114 oder 126?** Prüfe, ob der gewählte Loader ViceHook bereitstellt und die ASI nur einmal installiert ist. Prüfe nach dem Neustart `Vise.log` bei VISE oder `ViceHook.log` bei eigenständigem ViceHook.

Bei einem Update genügt es, die ASI auszutauschen. Der Einzel-Download und die ASI im ZIP sind identisch. Fehlt die INI, verwendet RouteGuide die Standardwerte. Die Datei wird dabei nicht automatisch angelegt.

## Unterwegs

| Situation | Was du siehst |
| --- | --- |
| Du steuerst ein Auto, Motorrad, Fahrrad oder Quad | Zielsäule und bei sichtbarer Straßenroute bis zu zwei kommende Abbiegungen |
| Du gehst zu Fuß | Zielsäule, bei einem eigenen Wegpunkt auch ohne Straßenroute |
| Du steuerst ein Boot, einen Jetski, ein Flugzeug, einen Hubschrauber, einen Zug oder ein anderes Fahrzeug | Zielsäule, sobald das Spiel dich als Fahrer oder Piloten erkennt |
| Du fährst als Passagier mit | Keine RouteGuide-Markierungen |

Die zweite Abbiegestelle erscheint schwächer als die erste. Je nach Tempo reicht die Vorschau von 180 bis 700 m. Bei einer Kehrtwende steigen die Pfeile in einem Bogen an und senken sich zur Gegenfahrbahn. Die einzelnen Pfeile blenden zwischen 20 und 5 m Entfernung aus.

**Am Ziel** wird die Säule schmaler und verblasst. Mit `ShowDestination=1` und `ClearWaypointOnArrival=1` entfernt RouteGuide deinen persönlichen Wegpunkt bei höchstens 7 m horizontalem Abstand und höchstens 3 m Höhenunterschied. Das gilt nur bei bestätigter Höhe und unverändertem Wegpunkt. Mit Flugzeugen und Hubschraubern musst du zuerst landen.

**Missionen** können eine Markierung für feste Ziele mit sichtbarer GPS-Route erhalten. Personen, Fahrzeuge als Ziel, ausgeblendete Missionsrouten und Rennstrecken sind ausgeschlossen. Den Missionsfortschritt steuert das Spiel.

## Einstellungen

Schließe das Spiel und sichere `RouteGuide.ini`. Ändere im Abschnitt `[RouteGuide]` die Werte hinter `=`, speichere die Datei und starte das Spiel neu. In [RouteGuide.ini](../src/RouteGuide.ini) findest du zu allen 13 Optionen englische Erklärungen, Standardwerte und zulässige Bereiche. Am Ende stehen Beispiele für dezente und gut sichtbare Markierungen.

Mit `ArrowSizePercent=75` und `BeaconWidthPercent=60` werden die Pfeile kleiner und die Säule schmaler. `ShowSecondTurn=0` zeigt nur die nächste Abbiegung. Für eigene Farben setzt du `UseMapColor=0` und gibst bei `WaypointColor` und `MissionColor` jeweils sechs Hexadezimalstellen ohne `#` ein. Das Spiel wählt den nächsten verfügbaren Farbton.

## Wenn etwas fehlt

- Prüfe nach dem Laden eines Spielstands `Vise.log` oder `ViceHook.log` auf `RouteGuide 1.0.1` und `native race chevron and cylinder available`. Zu Fuß ist bei einem eigenen Wegpunkt ab 30 m Entfernung mit Standardeinstellungen der Eintrag `foot, goal=created (1), native arrows=0` zu erwarten.
- Ohne verwertbare Straßendaten können Pfeile fehlen. Bei wenigen GPS-Punkten kann auch eine Kurve als Abbiegung erscheinen. Hindernisse und belegte Markerplätze begrenzen die Anzahl der Pfeile. Spät geladene Objekte können sie verdecken. Eine entfernte Säule kann vor der Kulisse erscheinen.
- **Deinstallation** – Spiel schließen und nur `RouteGuide.asi` und `RouteGuide.ini` entfernen. Änderungen in anderen Navigationsmods bei Bedarf zurücksetzen.

## Quellen und Hinweise

[Quellen und Danksagungen](../README.md#credits-and-notices) · [Lizenzhinweise](../NOTICES.txt) · **banane-dev**
