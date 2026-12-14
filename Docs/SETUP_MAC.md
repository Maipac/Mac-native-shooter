# Einrichtung auf dem Mac

Diese Anleitung ist für Apple-Silicon-Macs (z. B. dein M5). Das Projekt ist für **Unreal Engine 5.9** eingestellt (erschienen am 10. Dezember 2026). Die ersten Tests zeigen, ob alles passt: Der Code wurde gegen die Engine-APIs der 5.x-Reihe geschrieben, aber noch nie mit 5.9 übersetzt.

## 1. Voraussetzungen installieren

1. **Xcode**. Welche Version du brauchst, hängt von deinem macOS ab (Stand 14.12.2026):
   - **macOS 27 („Golden Gate“):** **Xcode 27 oder neuer** aus dem Mac App Store (kostenlos, rund 3 GB). Ältere Xcode-Versionen starten dort nicht, Apple listet Xcode 26.x nur für macOS 26. Dein Mac zeigt dann die Meldung „Xcode ist nicht kompatibel mit macOS Golden Gate“.
   - **macOS 15 („Sequoia“) oder macOS 26 („Tahoe“):** Laut Epic-Doku ist Xcode **26.0 bis 26.1.1** empfohlen (am besten 26.1.1) und **Xcode 26.4 nicht kompatibel**.
   - Prüfe deine Version mit `xcodebuild -version`. Danach Xcode einmal öffnen, die Lizenz bestätigen und zusätzliche Komponenten installieren lassen.
   - **Metal Toolchain (Pflicht):** Xcode 27 bringt den Metal-Compiler nicht mehr mit. Ohne ihn bricht Unreal beim Start mit „Fehler bei Xcode Metal Compiler … missing Metal Toolchain“ ab (getestet am 14.12.2026 mit Xcode 27.2). Einmalig im Terminal ausführen (Download von Apple): `xcodebuild -downloadComponent MetalToolchain`. Alternativ in Xcode unter *Settings → Components* das Metal Toolchain installieren.
   - Mit mehreren Xcode-Versionen auf dem Mac wählt `sudo xcode-select -s /Applications/Xcode.app/Contents/Developer` die aktive aus.
   - Getestet am 14.12.2026 auf einem M5 mit macOS 27.2.1: **Xcode 27.2 + Unreal 5.9 übersetzt das Projekt** (Ziel `NativeShooterEditor`, Mac, arm64). Zu 5.8 meldeten Nutzer, dass das Verpacken als `.app` mit Xcode 27 einen Fehler hatte (bei Epic als behoben markiert, in 5.8.4). Für unsere Tests aus dem Editor spielt das keine Rolle.
2. **Epic Games Launcher** installieren, bei Epic anmelden (ein kostenloses Konto genügt).
3. Im Launcher unter *Unreal Engine → Library* **Engine Version 5.9** installieren (mit der Option für macOS). Das sind viele Gigabyte, das dauert.
   - Epic Games Launcher vorher auf die neueste Version aktualisieren. Laut Epic-Release-Post haben Installationen von 5.8/5.9 mit einem Launcher älter als 0.132.0 nur die „Core Components“. Dann in der Engine-Verwaltung unter *Manage modules and plugins* zusätzlich **Engine Source** und **Templates & Feature Packs** aktivieren.
   - Standardordner: `/Users/Shared/Epic Games/UE_5.9`

Quellen: [macOS Development Requirements for Unreal Engine](https://dev.epicgames.com/documentation/en-us/unreal-engine/macos-development-requirements-for-unreal-engine), [Apple: Xcode-Versionen](https://developer.apple.com/support/xcode/) und der Epic-Forenthread [UE5.8 Unable to Build Game on macOS 27](https://forums.unrealengine.com/t/ue5-8-unable-to-build-game-on-macos-27/2746676).

## 2. Projekt holen und öffnen

```bash
git clone https://github.com/Maipac/Mac-native-shooter.git
cd Mac-native-shooter
git checkout main        # nach dem Merge; vorher: den Branch aus dem Pull Request
```

Dann `NativeShooter.uproject` doppelklicken. Fragt Unreal, ob es die fehlenden Module bauen soll, mit **Yes** bestätigen. Der erste Build dauert ein paar Minuten.

Falls der Build mit Fehlern abbricht: **das ist beim ersten Mal gut möglich**, denn der Code wurde ohne Unreal geschrieben und noch nie übersetzt. Kopiere die Fehlermeldungen (rote Zeilen mit `error:`) in den Chat, dann behebt Claude sie.

Passt die installierte Engine-Version nicht zu `5.9`, fragt Unreal, ob es das Projekt umwandeln soll. Sag Claude Bescheid, dann wird die Version im Projekt angepasst.

## 3. Spielen

**Im Editor:** Oben auf *Play* klicken. Es erscheint das Hauptmenü.

**Ohne Editor-Oberfläche (besser zum Testen mit zwei Spielern):**

```bash
Scripts/mac/play.sh          # startet ein Spielfenster mit dem Hauptmenü
```

Skript zweimal ausführen, dann hat man zwei Spieler auf einem Mac. Das Skript nimmt automatisch die neueste Engine unter `/Users/Shared/Epic Games`. Liegt die Engine woanders, vorher `UE_ROOT="/Pfad/zu/UE_5.9"` setzen.

## 4. LAN-Spiel testen

1. Fenster 1: Namen eingeben, **HOST LAN GAME**.
2. Fenster 2: **REFRESH LIST**, das Spiel in der Liste anklicken. Oder bei **JOIN BY IP** die IP des Hosts eintragen (`127.0.0.1` auf demselben Mac).
3. Auf dem Mac erscheint beim ersten Mal eine Meldung, ob das Programm Geräte im lokalen Netzwerk finden darf. **Erlauben**, sonst findet die Suche nichts.
4. Auf zwei Macs im selben WLAN oder Kabelnetz funktioniert es genauso. Zeigt die Liste nichts an, hilft **JOIN BY IP** (IP des Hosts steht unter Systemeinstellungen → WLAN → Details).

## Steuerung

| Taste | Aktion |
| --- | --- |
| W A S D | Bewegen |
| Maus | Umsehen |
| Linke Maustaste | Schießen |
| Rechte Maustaste | Zielen |
| Shift | Sprinten |
| Leertaste | Springen |
| C oder Strg | Ducken |
| R | Nachladen |
| 1 / 2 | Waffe wechseln |
| Tab (halten) | Scoreboard |
| Esc oder P | Pause-Menü |

Im Unreal-Editor fängt Esc das Spiel ab, deshalb gibt es zusätzlich **P** für die Pause.

## Wo liegt der Spielstand?

Das Profil (Name, Waffenauswahl) wird von Unreal automatisch lokal gespeichert, auf dem Mac unter `~/Library/Application Support/Epic/NativeShooter/Saved/SaveGames/` (bzw. im `Saved`-Ordner des Projekts, wenn du aus dem Editor spielst).
