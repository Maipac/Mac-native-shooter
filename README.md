# Native Shooter (Arbeitstitel)

Ein **originaler, realistischer Mehrspieler-Shooter** für **Mac und Windows**, gebaut mit **Unreal Engine 5** (C++).
Nur ein Modus: **Deathmatch** (jeder gegen jeden), bis zu **10 Spieler** im **LAN**.
Alle Grafiken und Sounds werden selbst erzeugt, es werden keine fremden Assets verwendet.

> Status: **Meilenstein 0** – das Spielgerüst steht als Code. Es wurde in der Cloud geschrieben und **noch nie gebaut oder gespielt**.
> Der erste Build auf dem Mac ist der nächste Schritt (siehe [Docs/SETUP_MAC.md](Docs/SETUP_MAC.md)).

## Was schon drin ist

- Deathmatch-Regeln: Kills zählen, Respawn nach 3 Sekunden, 10 Minuten oder 30 Kills, danach Siegerscreen und automatischer Neustart
- First-Person-Soldat: Laufen, Sprinten, Ducken, Springen, Zielen (ADS), Nachladen, Waffenwechsel
- 3 Waffen (ARX-7 Sturmgewehr, SMX-9 Maschinenpistole, P-12 Pistole) mit Streuung, Rückstoß, Kopftreffern, Munition
- LAN-Mehrspieler: Spiel hosten, Spiele im Netzwerk suchen und beitreten, oder per IP-Adresse
- Hauptmenü, Pause-Menü, HUD (Fadenkreuz, Trefferanzeige, Lebensleiste, Munition, Killfeed, Scoreboard)
- Eine Test-Arena, die komplett im Code gebaut wird (Container, Gebäude, Rampen, Kisten) – noch Graubox-Optik
- Lokales Spielerprofil (Name, Waffenauswahl) wird auf dem eigenen Rechner gespeichert

## Was noch fehlt (siehe Plan)

Echte Grafiken, Sounds, Charaktermodelle und Animationen, der Shop mit Aufsätzen und Visieren, mehrere Karten. Alles Weitere steht in [Docs/MILESTONES.md](Docs/MILESTONES.md).

## Schnellstart

1. Unreal Engine 5.8 über den Epic Games Launcher installieren und Xcode einrichten – Details in [Docs/SETUP_MAC.md](Docs/SETUP_MAC.md)
2. `NativeShooter.uproject` doppelklicken, mit „Yes“ bauen lassen
3. Im Editor auf **Play** klicken – oder ohne Editor-Oberfläche: `Scripts/mac/play.sh`

## Ordner

| Ordner | Inhalt |
| --- | --- |
| `Source/NativeShooter/` | Der gesamte Spielcode (C++) |
| `Config/` | Engine-Einstellungen (Netzwerk, Eingabe, Start-Modus) |
| `Scripts/` | Start-Skripte für Mac und Windows |
| `Docs/` | Plan, Einrichtung, Architektur |

Mehr zum Aufbau des Codes: [Docs/ARCHITECTURE.md](Docs/ARCHITECTURE.md)
