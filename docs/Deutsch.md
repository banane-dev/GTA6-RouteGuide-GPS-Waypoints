# RouteGuide · GPS-Pfeile und Wegpunkte für GTA VI

[**Version 1.0 herunterladen (ZIP)**](https://github.com/banane-dev/GTA6-RouteGuide-GPS-Waypoints/releases/download/v1.0/RouteGuide-1.0-VODKA.zip) · [Nur ASI](https://github.com/banane-dev/GTA6-RouteGuide-GPS-Waypoints/releases/download/v1.0/RouteGuide.asi) · [RouteGuide.ini](https://github.com/banane-dev/GTA6-RouteGuide-GPS-Waypoints/releases/download/v1.0/RouteGuide.ini) · [Versionshinweise](https://github.com/banane-dev/GTA6-RouteGuide-GPS-Waypoints/releases/tag/v1.0)

[English](../README.md) · [Français](Francais.md) · [Einstellungen](#einstellungen)

**Setz auf der Karte wie gewohnt einen Wegpunkt.** RouteGuide zeigt dir direkt an der Kreuzung mit den Rennpfeilen aus GTA VI, wo du abbiegen musst. Eine durchscheinende Lichtsäule markiert das Ziel. Wenn du um die Ecke parkst, kannst du ihr zu Fuß weiter folgen. Die Route berechnet das Spiel. Du brauchst weder ein zusätzliches Menü noch eine neue Taste.

## Installation

Für den **Story-Modus von GTA VI 1.0.2.1** unter Windows x64, Build **1794606036**, mit **VODKA** und **ViceHook**. Die Referenzversion von ViceHook ist 0.3.4. RouteGuide prüft den Spiel-Build beim Start. Nur für Einzelspieler.

1. Spiel schließen und **RouteGuide-1.0-VODKA.zip** entpacken.
2. `RouteGuide.asi` und `RouteGuide.ini` direkt in den VODKA-Ordner `mods` neben `ViceHook.dll` kopieren. Native Mods und ViceHook im Profil aktivieren.
3. Gegen doppelte Pfeile in **DriveHUD** die Option **Route in world** ausschalten. Tacho und **Route in HUD** können aktiv bleiben. Bei **x3GPS** in `x3gps.ini` unter `[x3gps]` den Wert `arrows=0` setzen.
4. Story-Modus starten. Zum Ausprobieren ein Ziel einige Straßen weiter hinter einer Abbiegung wählen.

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

Schließe das Spiel und sichere `mods\RouteGuide.ini`. Ändere im Abschnitt `[RouteGuide]` die Werte hinter `=`, speichere die Datei und starte das Spiel neu. In [RouteGuide.ini](../src/RouteGuide.ini) findest du zu allen 13 Optionen englische Erklärungen, Standardwerte und zulässige Bereiche. Am Ende stehen Beispiele für dezente und gut sichtbare Markierungen.

Mit `ArrowSizePercent=75` und `BeaconWidthPercent=60` werden die Pfeile kleiner und die Säule schmaler. `ShowSecondTurn=0` zeigt nur die nächste Abbiegung. Für eigene Farben setzt du `UseMapColor=0` und gibst bei `WaypointColor` und `MissionColor` jeweils sechs Hexadezimalstellen ohne `#` ein. Das Spiel wählt den nächsten verfügbaren Farbton.

## Wenn etwas fehlt

- Prüfe nach dem Laden eines Spielstands `mods\ViceHook.log` auf `RouteGuide 1.0` und `native race chevron and cylinder available`. Zu Fuß ist bei einem eigenen Wegpunkt ab 30 m Entfernung mit Standardeinstellungen der Eintrag `foot, goal=created (1), native arrows=0` zu erwarten.
- Ohne verwertbare Straßendaten können Pfeile fehlen. Bei wenigen GPS-Punkten kann auch eine Kurve als Abbiegung erscheinen. Hindernisse und belegte Markerplätze begrenzen die Anzahl der Pfeile. Spät geladene Objekte können sie verdecken. Eine entfernte Säule kann vor der Kulisse erscheinen.
- **Deinstallation** – Spiel schließen und nur `RouteGuide.asi` und `RouteGuide.ini` entfernen. Änderungen in anderen Navigationsmods bei Bedarf zurücksetzen.

## Quellen und Hinweise

[Quellen und Danksagungen](../README.md#credits-and-notices) · [Lizenzhinweise](../NOTICES.txt) · **banane-dev**
