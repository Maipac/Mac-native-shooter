# Einrichtung auf dem Mac

Diese Anleitung ist für Apple-Silicon-Macs (z. B. dein M5). Das Projekt wurde mit **Unreal Engine 5.8** aufgesetzt.

## 1. Voraussetzungen installieren

1. **Xcode** aus dem Mac App Store (oder von developer.apple.com). Laut Epic-Doku ist Xcode **26.0 bis 26.1.1** empfohlen, **Xcode 26.4 ist nicht kompatibel**. Prüfe deine Version mit `xcodebuild -version`. Danach einmal Xcode öffnen, die Lizenz bestätigen und zusätzliche Komponenten installieren lassen.
2. **Epic Games Launcher** installieren, bei Epic anmelden (ein kostenloses Konto genügt).
3. Im Launcher unter *Unreal Engine → Library* **Engine Version 5.8** installieren (mit der Option für macOS). Das sind viele Gigabyte, das dauert.
   - Standardordner: `/Users/Shared/Epic Games/UE_5.8`

Quelle für die Mac-Anforderungen: [macOS Development Requirements for Unreal Engine](https://dev.epicgames.com/documentation/en-us/unreal-engine/macos-development-requirements-for-unreal-engine).

## 2. Projekt holen und öffnen

```bash
git clone https://github.com/Maipac/Mac-native-shooter.git
cd Mac-native-shooter
git checkout main        # nach dem Merge; vorher: den Branch aus dem Pull Request
```

Dann `NativeShooter.uproject` doppelklicken. Fragt Unreal, ob es die fehlenden Module bauen soll, mit **Yes** bestätigen. Der erste Build dauert ein paar Minuten.

Falls der Build mit Fehlern abbricht: **das ist beim ersten Mal gut möglich**, denn der Code wurde ohne Unreal geschrieben und noch nie übersetzt. Kopiere die Fehlermeldungen (rote Zeilen mit `error:`) in den Chat, dann behebt Claude sie.

Passt die installierte Engine-Version nicht zu `5.8`, fragt Unreal, ob es das Projekt umwandeln soll. Sag Claude Bescheid, dann wird die Version im Projekt angepasst.

## 3. Spielen

**Im Editor:** Oben auf *Play* klicken. Es erscheint das Hauptmenü.

**Ohne Editor-Oberfläche (besser zum Testen mit zwei Spielern):**

```bash
Scripts/mac/play.sh          # startet ein Spielfenster mit dem Hauptmenü
```

Skript zweimal ausführen, dann hat man zwei Spieler auf einem Mac. Liegt die Engine woanders, vorher `UE_ROOT="/Pfad/zu/UE_5.8"` setzen.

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
