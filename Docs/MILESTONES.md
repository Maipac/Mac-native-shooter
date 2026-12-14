# Meilensteinplan

Ziel: ein originaler, realistischer Deathmatch-Shooter (Genre wie ein modernes Militär-Spiel, aber komplett eigene Namen, Optik und Inhalte), nativ auf Mac und Windows, LAN für bis zu 10 Spieler, mit Shop für Upgrades, Waffen-Loadouts und Aufsätzen.

Claude schreibt den gesamten Code und erzeugt alle Assets per Skript. Paul entscheidet, wie das Spiel sein soll, und testet auf seinem Mac.

## Ehrliche Grenzen der Cloud-Umgebung

Claude arbeitet in einer Cloud-Umgebung ohne Grafikkarte und ohne Unreal Editor. Deshalb gilt:

- **Geht in der Cloud:** C++-Code, Konfiguration, Skripte, prozedural erzeugte Texturen, Meshes und Sounds (per Python), Dokumentation, Code-Review.
- **Geht nicht in der Cloud:** den Code mit Unreal übersetzen, das Spiel starten, Screenshots machen, Karten im Editor bauen. Das passiert auf Pauls Mac.
- **Darum:** Jeder Meilenstein endet mit einem kurzen Test auf Pauls Mac. Paul schickt Fehlermeldungen oder Screenshots, Claude behebt sie. Bei Bedarf kann eine zweite Claude-Sitzung direkt auf Pauls Mac bauen und Fehler selbst beheben.
- **Möglicher Schub durch Unreal 5.9:** Laut Epic-Release-Post bringt 5.9 einen experimentellen Editor-Anschluss für KI-Agenten mit (Unreal MCP und Unreal Assistant, auch für Claude Code). Wenn der sich bewährt, kann Claude später Karten und Assets direkt im Editor auf Pauls Mac anlegen, statt nur Skripte zu schreiben.
- **Windows:** Der Code ist derselbe. Gebaut und getestet werden kann die Windows-Version aber nur auf einem Windows-PC (von einem Mac aus nicht möglich). Das wird erst gegen Ende gebraucht.

## Meilensteine

### M0 – Spielgerüst (dieser Pull Request)
Unreal-Projekt als reiner C++-Code, Deathmatch-Regeln, LAN (hosten, suchen, beitreten), First-Person-Charakter, drei Waffen, HUD, Menüs, Graubox-Arena aus Code.
**Test:** baut auf dem Mac, Menü erscheint, zwei Instanzen finden sich im LAN, man kann sich gegenseitig abschießen.

### M1 – Erster Test und Spielgefühl
Build-Fehler beheben, Steuerung und Waffengefühl abstimmen (Tempo, Rückstoß, Streuung), Beleuchtung und Belichtung der Arena anpassen, Performance auf dem M5 messen.
**Test:** Paul spielt 10 Minuten und sagt, was sich falsch anfühlt.

### M2 – Eigene Asset-Pipeline
Python-Werkzeuge im Repo, die Assets selbst erzeugen: realistische Materialien (Beton, Metall, Rost, Tarnmuster), Modelle (Container, Gebäude, Waffen, Requisiten) und synthetisierte Sounds (Schüsse, Schritte, Nachladen, Treffer). Ein Editor-Skript importiert alles automatisch ins Projekt. Außerdem eine echte Karte als Level-Datei statt der Code-Arena.
**Test:** Paul startet ein Skript, danach sieht und hört das Spiel deutlich besser aus.

### M3 – Charakter und Animationen
Soldatenmodell mit Skelett, Lauf-, Ziel-, Schieß- und Nachladeanimationen, Arme und Waffe in der Ego-Ansicht, Tod-Animationen statt Würfel-Puppe.

### M4 – Shop und Loadouts
Währung durch Kills und Match-Abschluss, lokal gespeichert. Shop-Menü: Waffen kaufen, Upgrades (z. B. Gesundheit, Laufgeschwindigkeit), Loadout-Menü, Aufsätze und Visiere (Rotpunkt, ACOG-artig, Sniper-Zielfernrohr, Schalldämpfer, Griffe, Magazine) mit sichtbaren Änderungen am Waffenmodell und an den Werten.

### M5 – Inhalt und Politur
Weitere Waffenklassen (Scharfschützengewehr, Schrotflinte, LMG), 2 bis 3 weitere Karten, Einstellungen (Mausempfindlichkeit, Grafik, Tasten, Lautstärke), Gamepad, Musik im Menü, Spielerfarben und Teamlose Spawn-Logik verbessern.

### M6 – Netzwerk-Test und Optimierung
Test mit vielen Spielern, Bandbreite und Latenz prüfen, Grafikqualitätsstufen für Mac und Windows, falls nötig getrennte Einstellungen.

### M7 – Auslieferung
Verpackte Mac-App und Windows-Version (`.app` und `.exe`), Installationsanleitung, Versionsnummer, Release auf GitHub.

## Entscheidungen, die schon feststehen

- Engine: Unreal Engine 5 (Version 5.9, erschienen am 10. Dezember 2026), ein Projekt für Mac und Windows
- Nur Deathmatch (jeder gegen jeden), 10 Spieler, LAN
- Fortschritt wird lokal gespeichert (Unreal SaveGame)
- Keine fremden Assets, keine Namen, Marken oder Inhalte aus bekannten Spielen
