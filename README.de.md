# Camera FPS Meter

[English](README.md) · **Deutsch**

Ein OBS-Studio-Plugin, das zeigt, wie viele Bilder deine Kamera **wirklich** liefert und wie viele davon **neuen** Bildinhalt haben.

Kameras fallen bei wenig Licht oder langer Belichtung oft auf 40 oder 30 Bilder pro Sekunde, während OBS weiter „60 FPS“ anzeigt. Das Plugin macht das live in OBS sichtbar.

> **Stand: frühe Version 0.1.0, bisher nur Linux.** Siehe [Einschränkungen](#einschränkungen).

## Was es zeigt

- **Geliefert** – Bilder pro Sekunde, die von der Quelle ankommen.
- **Neu** – Bilder pro Sekunde mit wirklich neuem Inhalt (wiederholte Bilder werden erkannt und nicht gezählt). Lässt sich das nicht sicher bestimmen, steht im Dock eine Spanne oder ein Fragezeichen statt einer geratenen Zahl.
- **Soll** – die gewünschte Bildrate (Standard: Ausgaberate von OBS). Eine Ampel zeigt, wie weit du darunter liegst.
- **Frame-Streifen** – die letzte Sekunde, ein Strich pro Takt: hoch = neu, kurz = Wiederholung, Umriss = Lücke.
- **Verlauf** – die letzten 30 Sekunden mit dem Soll als gestrichelter Linie.
- **Einbruch-Meldung** – der Rahmen des Docks färbt sich ein, und eine Meldung mit Uhrzeit bleibt stehen, bis du sie wegklickst.
- **Hinweis (als Vermutung)** – z. B. „Belichtungszeit zu lang“. Unter Linux mit V4L2-Kameras liest das Plugin außerdem (nur lesen), ob Fokus, Belichtung und Weißabgleich auf manuell oder Automatik stehen, und die manuelle Belichtungszeit, und vergleicht sie mit dem Takt deines Soll.
- **Ein/Aus-Knopf** – schaltet die Messung komplett ab, falls es mal Probleme gibt. Der Filter gibt dann jedes Bild unverändert zurück.
- **CSV-Aufzeichnung** – je eine Datei pro Bild und pro Sekunde zur späteren Auswertung.

## Installation (Linux, OBS 33)

1. Bauen (siehe unten) oder eine Release-Datei nehmen.
2. `tools/install-user.sh` ausführen. Es kopiert das Plugin nach  
   `~/.local/share/obs-studio/plugins/camera-fps-meter/camera-fps-meter.so` (+ `data/locale`).
3. OBS neu starten.
4. Rechtsklick auf die Kameraquelle → **Filter** → **Audio-/Videofilter** → **Camera FPS Meter**.
5. Dock über das Menü **Docks** → *Camera FPS Meter* öffnen.

Der alte Ort `~/.config/obs-studio/plugins/<Name>/bin/64bit` gilt in OBS 33 als *Legacy* und sollte nicht mehr benutzt werden.

## Bauen

Voraussetzungen: Entwicklungsdateien von OBS Studio 33 (`libobs`, `obs-frontend-api`), Qt 6 (Widgets), CMake ≥ 3.28, ein C++17-Compiler, SIMDe (`libsimde-dev`).

```sh
cmake --preset ubuntu-x86_64
cmake --build build_x86_64
ctest --test-dir build_x86_64        # automatische Tests (doctest)
tools/install-user.sh
```

## So wird gemessen

Der Filter betrachtet jedes ankommende Bild (Ankunftszeit über `os_gettime_ns`, weil die Zeitstempel der Quelle nicht bei jeder Kamera verlässlich sind) und vergleicht ein kleines Helligkeitsraster (96×54 Punkte) mit dem vorherigen Bild. Der Messkern ist reines C++ ohne OBS-Abhängigkeit und hat automatische Tests. Bilder mit zu geringem Unterschied gelten als Wiederholung; die Schwelle wird aus den Daten der laufenden Kamera abgeleitet (kein fester Wert). Der Filter verändert das Video nie.

`tools/gegenprobe.py` ist eine unabhängige Gegenprobe: Sie spielt Testvideos mit bekannter Wahrheit ab (60 neue, 30 auf 60 wiederholt, 24 auf 60, Rauschen, Standbild …) in einer getrennten OBS-Instanz und vergleicht die Zahlen des Plugins.

## Einschränkungen

- **Zuerst Linux.** Getestet unter Pop!_OS mit OBS 33.0.2 und einer V4L2-Webcam (MJPEG 1080p60). Windows ist für 1.0 geplant und **noch nicht gebaut oder getestet**. macOS ist ungetestet.
- Das Auslesen von Automatik und Belichtung geht nur bei V4L2-Kameras (Linux). Anderswo zeigt das Dock nur den allgemeinen Hinweis.
- Noch nicht getestet: Capture Cards, DSLM über HDMI, H.264/HEVC-Quellen, PipeWire-Kameras, GPU-Bilder.
- Der Filter arbeitet auf Quellen, die Bilder asynchron liefern (Kameras, Capture Cards), nicht auf Spiel- oder Bildschirmaufnahme.
- Log-Zeilen und CSV-Kopfzeilen sind derzeit deutsch.

## Sprachen

Das Dock folgt der OBS-Sprache (Deutsch und Englisch, Englisch als Rückfall).

## Lizenz

GPL-2.0-or-later, siehe [LICENSE](LICENSE). Entstanden aus dem [OBS-Plugin-Template](https://github.com/obsproject/obs-plugintemplate).
