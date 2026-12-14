# Aufbau des Codes

Alles liegt im C++-Modul `NativeShooter` (`Source/NativeShooter/`). Es gibt **keine Blueprints und keine Assets**: Eingabe, Arena, Waffen, Figuren und Menüs werden im Code erzeugt. Das hält das Projekt als Text in Git und macht es für Claude bearbeitbar. Echte Assets kommen in Meilenstein 2.

## Ablauf

1. Start: `GlobalDefaultGameMode` ist `AShooterMenuGameMode`. Das Hauptmenü (`SMainMenuWidget`, Slate) liegt über einer kreisenden Kamera in der Arena.
2. **Host:** `UShooterGameInstance::HostLanGame` legt über das Online-Subsystem *Null* eine LAN-Sitzung an und lädt die Karte mit `?listen?game=…ShooterGameMode`.
3. **Beitreten:** Suche (`FindLanGames`) liefert Sitzungen im Netzwerk, `JoinFoundServer` löst die Adresse auf und macht `ClientTravel`. Alternativ `JoinAddress` mit einer IP.
4. Im Match regelt `AShooterGameMode` alles auf dem Server: Spawn, Kills, Respawn, Uhr, Matchende, Neustart per `ServerTravel`.

## Klassen

| Bereich | Klasse | Aufgabe |
| --- | --- | --- |
| Core | `AShooterGameMode` / `AShooterMenuGameMode` | Deathmatch-Regeln (nur Server) / Menü-Modus |
| Core | `AShooterGameState` | Matchphase, Uhr, Punktelimit, Killfeed-Broadcast |
| Core | `AShooterPlayerState` | Kills, Tode, gewähltes Loadout |
| Core | `AShooterPlayerController` | Eingabe (Enhanced Input, im Code gebaut), Pause-Menü |
| Core | `UShooterGameInstance` | LAN-Sitzungen, lokales Profil (SaveGame) |
| Character | `AShooterCharacter` | Ego-Soldat, Leben, Tod, Waffen, Trefferzonen (Kopf, Torso, Beine) |
| Character | `UShooterMovementComponent` | Sprint und Zielen als vorhergesagte Bewegung (kein Ruckeln im Netzwerk) |
| Weapons | `AShooterWeapon` | Waffe mit Trefferprüfung auf dem Server (Hitscan), Munition, Nachladen |
| Weapons | `FWeaponCatalog` | Tabelle aller Waffen und Werte (später auch für den Shop) |
| World | `AArenaBuilder` | Baut Arena, Sonne, Himmel und Nebel im Code. Läuft auf jedem Rechner identisch |
| World | `ShooterVisuals` | Hilfsfunktionen, um Formen aus den Standard-Meshes der Engine zu bauen |
| UI | `AShooterHUD` | HUD auf der Canvas |
| UI | `SMainMenuWidget`, `SPauseMenuWidget` | Menüs (Slate) |

## Netzwerk-Grundregeln

- Der Server entscheidet über Treffer, Schaden, Leben, Munition und Punkte.
- Der Client schickt nur Eingaben (Feuer, Nachladen, Waffenwechsel) und die vorhergesagte Bewegung.
- Schuss-Effekte (Mündungsfeuer, Leuchtspur, Einschlag, Rückstoß) kommen über eine replizierte „Shot“-Meldung der Waffe.
- Im LAN ist die Latenz klein, deshalb gibt es bewusst noch keine Treffer-Vorhersage auf dem Client.

## Bekannte Vereinfachungen (kommen später)

- Die Figur ist eine Würfel-Puppe (Meilenstein 3), die Arena eine Graubox (Meilenstein 2).
- Es gibt noch keine Sounds (Meilenstein 2).
- Das Loadout des ersten Spawns kann noch das Standard-Loadout sein, weil das Profil erst kurz nach dem Beitritt beim Server ankommt.
- Match-Neustart nutzt normales (nicht nahtloses) Reisen, dabei gibt es einen kurzen Ladebildschirm.
