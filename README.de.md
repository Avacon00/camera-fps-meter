<div align="center">

# Camera FPS Meter

**Sieh live in OBS Studio 33+, wie viele Bilder deine Kamera *wirklich* liefert.**

[![Lizenz: GPL-2.0-or-later](https://img.shields.io/badge/Lizenz-GPL--2.0--or--later-blue.svg)](LICENSE)
![OBS Studio 33+](https://img.shields.io/badge/OBS%20Studio-33%2B-302E31)
![Linux](https://img.shields.io/badge/Linux-getestet-2ea44f)
![Windows](https://img.shields.io/badge/Windows%2010%2F11-ungetestete%20Beta-yellow)
[![Release 0.1.3-beta1](https://img.shields.io/badge/Release-0.1.3--beta1-orange)](https://github.com/Avacon00/camera-fps-meter/releases/tag/0.1.3-beta1)

[English](README.md) · **Deutsch**

[Download & Installation](#installation) · [Das Dock im Überblick](#was-du-im-dock-siehst) · [Warum wenig Licht FPS kostet](#belichtung-der-übliche-verdächtige) · [In 3 Schritten in OBS](#erste-schritte-in-obs) · [Schnelle Hilfe](#schnelle-hilfe--fehlerbehebung) · [So funktioniert es](#so-funktioniert-es) · [Selber bauen](#selber-bauen)

<br>

**Kein Python oder Zusatztools nötig** · **Verändert dein Video nie (~10 µs/Bild)** · **Zeigt `„?“` statt zu raten**

<table>
<tr>
<td align="center"><img src="docs/images/dock-ok-de.png" width="305" alt="Dock mit flüssigen 60 FPS"><br><sub><b>Flüssig:</b> 60 geliefert · 60 neue Bilder/s</sub></td>
<td align="center"><img src="docs/images/dock-drop-de.png" width="305" alt="Dock mit Einbruch auf 40 FPS und Einbruch-Meldung"><br><sub><b>Einbruch erkannt:</b> OBS sendet 60, die Kamera liefert nur 40</sub></td>
</tr>
</table>

<sub>Echtes Dock-Widget, gerendert mit Einzelbild-Aufzeichnungen einer 1080p60-USB-Webcam.</sub>

</div>

---

## Wozu das Ganze?

Unten rechts in OBS steht **60 FPS**. Deine Facecam wirkt trotzdem ruckelig. Warum?

Viele Webcams fallen bei gedimmtem Licht lautlos auf **40 oder sogar 30 Bilder pro Sekunde**: Die Belichtungszeit wird länger als ein Bildtakt, also lässt die Kamera Bilder einfach weg. OBS zeigt weiter seine eigene *Ausgaberate* (60), und nirgendwo steht, dass von der Kamera viel weniger Bilder nachkommen. Capture Cards und spiegellose Kameras machen oft das Gegenteil: Sie **wiederholen** das vorige Bild, um ein 30-FPS-Kamerabild auf ein 60-FPS-Signal aufzufüllen.

**Camera FPS Meter** prüft jedes ankommende Bild und trennt die beiden Zahlen, auf die es ankommt:

<div align="center">
<img src="docs/images/delivered-vs-new.de.svg" width="720" alt="Drei Beispiele: gesunde Kamera (60/60), Quelle wiederholt Bilder (60/30), Kamera lässt Bilder weg (40/40)">
</div>

- **Geliefert** – wie viele Bilder pro Sekunde überhaupt von der Kamera oder Capture Card ankommen.
- **Neu** – wie viele davon wirklich einen *neuen* Bildinhalt zeigen (Wiederholungen werden erkannt und abgezogen).

---

## Was du im Dock siehst

<table>
<tr>
<td width="365"><img src="docs/images/dock-automation-de.png" width="355" alt="Das Camera-FPS-Meter-Dock mit den Nummerierungen 1 bis 8"></td>
<td valign="top">

1. **Ampel & Status** – grün (≥ 95 % vom Soll), gelb (≥ 75 %), darunter rot. 1 Sekunde Haltezeit verhindert nervöses Flackern an Grenzwerten.
2. **Große Zahl** – wirklich *neue* Bilder pro Sekunde. Lassen sich Wiederholungen und neue Bilder nicht sauber trennen (z. B. bei einem völlig stillstehenden Motiv), erscheint **`?`** samt Spanne statt einer geratenen Zahl.
3. **Soll / Geliefert / Neu** – direkt untereinander. Das Soll übernimmt standardmäßig deine OBS-Ausgaberate.
4. **Frame-Streifen** – die letzte Sekunde, ein Strich pro Takt: hoch = neues Bild, kurz = Wiederholung, Umriss = fehlendes Bild (Lücke).
5. **30-Sekunden-Verlauf** – Live-Kurve im Vergleich zum Soll (gestrichelte Linie).
6. **Ursachen-Hinweis** – ehrlich als *Vermutung* formuliert, solange gemessene Belichtungsdaten die Ursache nicht eindeutig belegen.
7. **Kamera-Automatik** – liest aus, ob Fokus, Belichtung und Weißabgleich auf `Manuell` oder `Automatik` stehen (Linux: V4L2; Windows: DirectShow – siehe [Einschränkungen](#einschränkungen-und-mithilfe)).
8. **Bedienung** – Soll-FPS wählen, aktuellen Messwert per Klick übernehmen, **Messung komplett ausschalten** oder Diagnose-CSV aufzeichnen.

</td>
</tr>
</table>

Das Dock passt sich automatisch an dunkle und helle OBS-Themes an:

<div align="center"><img src="docs/images/dock-ok-light-de.png" width="250" alt="Das Dock in einem hellen OBS-Theme"></div>

### Bleibende Einbruch-Meldung

Fällt die Kamera mitten im Stream von „flüssig“ auf „unter dem Soll“, färbt sich der Rahmen des Docks ein und oben bleibt ein Banner mit Uhrzeit stehen, bis du es wegklickst – so bemerkst du auch kurze Einbrüche im Nachhinein.

### Belichtung: der übliche Verdächtige

<div align="center">
<img src="docs/images/exposure-budget.de.svg" width="720" alt="Zeitdiagramm: 14,9 ms, 23,8 ms und 33,3 ms Belichtungszeit im Vergleich zum 16,7-ms-Zeitfenster bei 60 FPS">
</div>

Eine Kamera kann kein Bild schneller fertigstellen, als seine Belichtung dauert. Bei 60 FPS bleiben pro Bild höchstens **1000 ÷ 60 = 16,7 ms**. Sobald eine manuelle Einstellung – oder die Kamera-Automatik im Dunkeln – länger belichtet, verpasst die Kamera Takte und fällt auf ~40 oder 30 FPS.

Unter **Linux (V4L2)** liest das Plugin die Belichtungszeit (nur lesend) aus und gleicht sie direkt mit deinem Soll ab:

| Befund des Plugins | Anzeige im Dock |
|---|---|
| Manuelle Belichtung **länger** als ein Takt | *„Belichtungszeit zu lang: 23,8 ms, erlaubt sind höchstens 16,7 ms“* |
| Manuelle Belichtung passt, Rate trotzdem niedrig | *„Belichtungszeit ist nicht der Grund“* → USB-Bandbreite, Hub, Format oder Kamera-DSP prüfen |
| Belichtung auf **Automatik** und Rate niedrig | Vermutung: Automatik verlängert im Dunkeln die Belichtung → auf manuell stellen |
| Nicht auslesbar (Capture Cards, PipeWire, macOS …) | Allgemeine Vermutung anhand des gemessenen Bildabstands |

Unter **Windows (DirectShow)** zeigt das Plugin, ob Fokus, Belichtung und Weißabgleich auf `Automatik` oder `Manuell` stehen. Den Millisekunden-Wert lässt es dort bewusst weg: DirectShow meldet ihn nur in groben Zweierpotenz-Stufen (`log2` Sekunden) – echte 20 ms könnten sonst fälschlich als „passt in 16,7 ms“ durchgehen.

**Echte Messung an einer 1080p60-USB-Webcam** (Fokus, Belichtungsmodus und Weißabgleich manuell; nur die Belichtungszeit verstellt):

| Manuelle Belichtungszeit | Wirklich neue Bilder / s | Urteil im Dock |
|---|---|---|
| `23,8 ms` | **42** | Rot – *„etwa 24 ms“* (vom Plugin geschätzt, bevor wir nachgesehen hatten) |
| `14,9 ms` | **59,4** (Mittel über 58 s) | Grün – flüssig |

---

## Installation

Alle fertigen Pakete hängen am **[Release `0.1.3-beta1`](https://github.com/Avacon00/camera-fps-meter/releases/tag/0.1.3-beta1)**.

| Dein System | Welche Datei herunterladen? | Installation | Stand |
|---|---|---|---|
| **[1. Windows 10 / 11 (64 Bit)](#1-windows-10--11)** | `camera-fps-meter-0.1.3-windows-x64.zip` | ZIP entpacken → Doppelklick auf `install.bat` | ⚠️ Ungetestete Beta |
| **[2. Ubuntu / Pop!_OS / Debian / Mint](#2-ubuntu--pop_os--debian--linux-mint)** | `camera-fps-meter-0.1.3-linux-x86_64.tar.xz` *(oder `.deb`)* | `./install.sh` *(ohne sudo)* oder `sudo apt install ./*.deb` | ✅ Getestet (OBS 33.0.2) |
| **[3. Arch Linux / CachyOS / Manjaro](#3-arch-linux--cachyos--manjaro--endeavouros)** | `camera-fps-meter-0.1.3-linux-x86_64.tar.xz` *(oder `PKGBUILD`)* | `./install.sh` *(ohne sudo)* oder `makepkg -si` | ⚠️ Pfade geprüft, Live-Test offen |

> [!IMPORTANT]
> **Voraussetzung ist OBS Studio 33 oder neuer (64 Bit).** OBS 32 und älter suchen Plugins in einem anderen Ordner und werden nicht unterstützt. **Kein Python, kein FFmpeg und keine Hintergrund-Skripte nötig** – jedem Paket liegt außerdem eine Offline-Anleitung (`ANLEITUNG-WINDOWS.txt` bzw. `ANLEITUNG-LINUX.txt`, Deutsch & Englisch) bei.

---

### 1. Windows 10 / 11

> [!WARNING]
> **Ungetestete Beta.** Der Windows-Build kompiliert fehlerfrei mit MSVC und besteht alle 53 Kern-Tests in der CI, lief aber noch nicht in einem echten Windows-OBS (inkl. DirectShow-Kamera-Automatik). [Gib uns gerne kurz Bescheid](https://github.com/Avacon00/camera-fps-meter/issues), wie es auf deinem PC läuft!

**Checkliste für ein ganz frisches Windows:**
- **OBS Studio 33+** (64 Bit) von [obsproject.com](https://obsproject.com/de/download).
- **Microsoft Visual C++ 2015–2022 Redistributable (x64):** Hast du OBS über den normalen OBS-Installer installiert, **ist sie bereits automatisch drauf**. Nur bei einem komplett frischen Windows *mit* OBS als Portable-ZIP einmalig [`vc_redist.x64.exe` direkt von Microsoft](https://aka.ms/vs/17/release/vc_redist.x64.exe) installieren (`install.bat` prüft das automatisch und bietet den Link bei Bedarf an).

**Empfohlene Installation (`install.bat`):**
1. OBS Studio schließen.
2. `camera-fps-meter-0.1.3-windows-x64.zip` von der [Release-Seite](https://github.com/Avacon00/camera-fps-meter/releases/tag/0.1.3-beta1) herunterladen.
3. **Rechtsklick auf die ZIP-Datei → Alle extrahieren… → Extrahieren** *(starte `install.bat` nicht direkt aus der ungeöffneten ZIP-Vorschau des Explorers)*.
4. Im entpackten Ordner **`install.bat` doppelt anklicken** und die Windows-Abfrage nach Administratorrechten mit **Ja** bestätigen – das Skript prüft laufendes OBS sowie die Visual-C++-Runtime und kopiert alles nach `C:\ProgramData\obs-studio\plugins\camera-fps-meter\`.
5. OBS starten und weiter bei **[Erste Schritte in OBS](#erste-schritte-in-obs)**.
6. **Deinstallieren:** OBS schließen und `uninstall.bat` doppelt anklicken.

<details>
<summary><b>Manuelle Installation (ohne Skript) &amp; OBS im Portable-Modus</b></summary>

1. OBS Studio schließen.
2. `C:\ProgramData\obs-studio\plugins` oben in die Adresszeile des Windows-Explorers kopieren und Enter drücken (`C:\ProgramData` ist standardmäßig versteckt; fehlende Unterordner einfach anlegen).
3. Den Ordner `camera-fps-meter` aus dem ZIP dort hineinlegen, sodass diese Datei existiert:
   ```text
   C:\ProgramData\obs-studio\plugins\camera-fps-meter\bin\64bit\camera-fps-meter.dll
   ```
4. **OBS im Portable-Modus (`--portable` / `portable_mode.txt`):** Im Portable-Modus liest OBS `C:\ProgramData` nicht aus. Kopiere dann `camera-fps-meter\bin\64bit\camera-fps-meter.dll` nach `<Dein-OBS-Ordner>\obs-plugins\64bit\` und den Inhalt von `camera-fps-meter\data\` nach `<Dein-OBS-Ordner>\data\obs-plugins\camera-fps-meter\`.

</details>

---

### 2. Ubuntu / Pop!_OS / Debian / Linux Mint

**Checkliste für ein frisches System:**
- **OBS Studio 33+** als **natives Paket der Distribution / PPA** (`ppa:obsproject/obs-studio`), x86_64, Qt ≥ 6.4, glibc ≥ 2.34.
- **Kein Flatpak-OBS** aus dem Pop!_Shop / Software-Center nutzen: Flatpak sperrt OBS in eine Sandbox, die normale Plugin-Pfade ignoriert (`install.sh` erkennt Flatpak automatisch und warnt dich). Keine weiteren Runtimes nötig – `obs-studio` bringt Qt 6 automatisch mit.

**Weg A – Empfohlen (für dein Benutzerkonto, ohne `sudo`):**
```sh
tar xJf camera-fps-meter-0.1.3-linux-x86_64.tar.xz
cd camera-fps-meter-0.1.3-linux-x86_64
./install.sh          # prüft auf Flatpak, OBS >= 33 & Bibliotheken; installiert nach ~/.local/share/obs-studio/plugins/camera-fps-meter
```
OBS neu starten, dann weiter mit **[Erste Schritte in OBS](#erste-schritte-in-obs)**. Jederzeit entfernbar mit `./uninstall.sh`.

**Weg B – Systemweites `.deb`-Paket (Ubuntu 26.04, Pop!_OS 26.04, Debian 13+):**
```sh
sudo apt install ./camera-fps-meter-0.1.3-x86_64-linux-gnu.deb
```

---

### 3. Arch Linux / CachyOS / Manjaro / EndeavourOS

> [!NOTE]
> Installationspfade (`/usr/lib/obs-modules/plugins`) und Binärkompatibilität sind geprüft; ein Testbericht von einem laufenden Arch / CachyOS steht noch aus – [Rückmeldung willkommen](https://github.com/Avacon00/camera-fps-meter/issues)!

**Checkliste für ein frisches Arch / CachyOS:**
- Natives **OBS Studio 33+** über `pacman` installieren (**nicht Flatpak**):
  ```sh
  sudo pacman -S obs-studio
  ```
  Damit werden `qt6-base` und alle benötigten Bibliotheken direkt mitinstalliert.

**Weg A – Schnellstart aus dem fertigen `.tar.xz` (ohne `sudo`):**
```sh
tar xJf camera-fps-meter-0.1.3-linux-x86_64.tar.xz
cd camera-fps-meter-0.1.3-linux-x86_64
./install.sh
```

**Weg B – Sauber als natives `pacman`-Paket über [`packaging/arch/PKGBUILD`](packaging/arch/PKGBUILD):**
```sh
sudo pacman -S --needed base-devel git cmake ninja simde obs-studio qt6-base
git clone https://github.com/Avacon00/camera-fps-meter.git
cd camera-fps-meter/packaging/arch
makepkg -si           # lässt alle 53 Tests laufen und installiert per pacman (entfernen mit: sudo pacman -R camera-fps-meter)
```

---

## Erste Schritte in OBS

<div align="center">
<img src="docs/images/first-steps.de.svg" width="720" alt="Drei-Schritte-Übersicht: 1. Installer starten, 2. Camera FPS Meter oben unter Audio-/Videofilter anlegen (nicht unten bei Effektfilter), 3. Menü Docks öffnen">
</div>

1. **Filter auf die Kamera legen:** Rechtsklick auf deine Kamera- / Videoaufnahmequelle → **Filter** → in der **oberen** Liste (**Audio-/Videofilter**, *nicht* unten bei Effektfilter!) auf **`+`** klicken → **Camera FPS Meter**.
2. **Dock einblenden:** Oben in der OBS-Menüleiste auf **Docks** → **Camera FPS Meter** klicken und das Dock an einen freien Platz in deinem OBS-Layout ziehen.
3. **Soll-Bildrate festmachen:** Einmal dein normales Stream-Licht einschalten und auf **Aktuellen Wert als Soll übernehmen** klicken (besonders praktisch, wenn deine Kamera gewollt mit 30 oder 50 FPS in einem 60-FPS-OBS läuft).

> [!TIP]
> Stelle unter *Einstellungen → Video → Übliche FPS-Werte* sicher, dass deine OBS-Ausgaberate **mindestens so hoch** ist wie die Bildrate deiner Kamera (z. B. OBS auf 60 FPS für eine 60-FPS-Webcam), da OBS einem Filter höchstens ein Bild pro eigenem Ausgabetakt weiterreicht.

---

## Schnelle Hilfe & Fehlerbehebung

| Problem | Ursache & schnelle Lösung |
|---|---|
| *„Camera FPS Meter“ fehlt beim Klick auf `+` im Filterfenster* | Du hast unten bei *Effektfilter* auf `+` geklickt – klicke in der **oberen** Liste (**Audio-/Videofilter**) auf **`+`**. Die Quelle muss außerdem eine asynchrone Kamera-/Videoquelle sein (keine Spiel- oder Bildschirmaufnahme). |
| *Weder Filter noch Dock tauchen nach dem OBS-Neustart auf* | 1) Unter **Hilfe → Über** prüfen: Es muss **OBS Studio 33+** sein. 2) Unter Linux prüfen, dass du das native `obs`-Paket gestartet hast und **nicht Flatpak-OBS**. 3) Unter Windows bei `portable_mode` den Aufklapp-Hinweis zur manuellen Portable-Installation beachten. |
| *`install.bat` meldet unter Windows, Dateien wurden nicht gefunden* | `install.bat` wurde direkt in der ungeöffneten ZIP-Vorschau des Windows-Explorers doppelt angeklickt. Erst Rechtsklick auf die `.zip` → **Alle extrahieren…**, dann `install.bat` aus dem neuen Ordner starten. |
| *Frisches Windows + Portable-OBS: Plugin wird trotz richtigem Pfad nicht geladen* | Einmalig die offizielle Microsoft-Runtime [`vc_redist.x64.exe`](https://aka.ms/vs/17/release/vc_redist.x64.exe) (Visual C++ 2015–2022 x64) installieren und OBS neu starten. |
| *Die große Zahl zeigt `?` („unsicher“) statt einer FPS-Zahl* | Das Kamerabild bewegt sich fast gar nicht (z. B. Objektivdeckel drauf oder Standbild) – Rauschen und Wiederholungen sind dann ununterscheidbar. Kurz die Hand vor die Linse halten, dann erscheint sofort der Live-Wert. |

Immer noch nichts zu sehen? Öffne in OBS **Hilfe → Protokolldateien → Aktuelles Protokoll anzeigen**, suche nach `camera-fps-meter` und hänge diese Zeilen (gerne zusammen mit einer CSV-Aufzeichnung aus dem Dock) an ein [GitHub-Issue](https://github.com/Avacon00/camera-fps-meter/issues).

---

## So funktioniert es

<div align="center">
<img src="docs/images/how-it-works.de.svg" width="720" alt="Ablauf: Kamera, OBS-Quelle, Filter Camera FPS Meter, Messkern, Dock / CSV / Log">
</div>

- **Unverändertes Videosignal:** Der Filter liest je Bild nur ein winziges **96 × 54 Helligkeitsraster** und reicht das Originalbild unangetastet weiter.
- **Lernende Duplikat-Schwelle:** Weil MJPEG-Webcams und Capture Cards völlig unterschiedlich stark rauschen, lernt der Messkern die Trennschwelle laufend aus dem Signal statt mit einem starren Wert zu raten. Trennen die Daten nicht sauber, meldet das Dock ehrlich **unsicher**.
- **Ankunftszeit als Zeitbasis:** Verwendet die monotone Ankunftszeit in OBS, weil Treiber-Zeitstempel bei manchen Kamerapfaden (z. B. PipeWire) fehlen oder springen.
- **Kaum messbare CPU-Last:** Rund **10 µs pro 1080p-Bild** (~0,06 % eines CPU-Kerns bei 60 FPS). Das Auslesen der Kamera-Automatik läuft alle 15 Sekunden in einem eigenen Hintergrund-Thread und ruht komplett, sobald du auf *Messung ausschalten* klickst.

### Geprüfte Genauigkeit (`tools/gegenprobe.py`)

Eine automatische Gegenprobe spielt 6 MJPEG-Testvideos mit **bekannter Wahrheit** in einer getrennten OBS-33.0.2-Instanz ab und vergleicht Messwert und Wahrheit:

| Testvideo (geliefert / wirklich neu) | Anzeige im Plugin | Ergebnis |
|---|---|---|
| `60 / 60` | `60,0 / 60,0` | ✅ |
| `60 / 30` (30 FPS auf 60 verdoppelt) | `60,0 / 30,0` | ✅ |
| `60 / 24` (3:2-Pulldown auf 60) | `60,0 / 24,0` | ✅ |
| `60 / 30` + frisches Bildrauschen auf jeder Kopie | `60,0 / 30,0` (*getrennt*) | ✅ |
| `40 / 40` | `40,0 / 40,0` | ✅ |
| `60 / 60`, aber fast stehender Verlauf + Rauschen | *„unsicher“*, Spanne `0–60` (enthält die Wahrheit) | ✅ ehrlich |

---

## FAQ

**Verändert das Plugin mein Bild oder erzeugt es Verzögerung?** Nein. Es liest nur 5.184 Helligkeitswerte in rund 10 µs und gibt denselben Bildzeiger unverändert an OBS zurück. Mit *Messung ausschalten* tut der Filter gar nichts mehr.

**Sehen meine Zuschauer das Dock im Stream?** Nein. Das Dock ist nur Teil deiner OBS-Oberfläche – im Stream-Bild landet nichts.

**Folgt das Dock der eingestellten OBS-Sprache?** Ja. Deutsch (`de-DE`) und Englisch (`en-US`) sind eingebaut und richten sich automatisch nach deiner OBS-Sprache.

**Werden irgendwohin Daten gesendet?** Nein – kein Netzwerkzugriff, keine Telemetrie. CSV-Dateien entstehen nur lokal auf deinem Rechner, wenn du selbst auf *Aufzeichnung starten* klickst (Linux: `~/.config/obs-studio/plugin_config/camera-fps-meter/recordings/`, Windows: `%APPDATA%\obs-studio\plugin_config\camera-fps-meter\recordings\`).

---

## Selber bauen

Das brauchst du nur, wenn du selbst am Code schrauben oder für eine andere Distribution paketieren möchtest.

<details>
<summary><b>Unter Linux bauen (Ubuntu / Debian / Fedora / Arch)</b> – zum Aufklappen klicken</summary>

Benötigt CMake ≥ 3.28, Ninja, einen C++17-Compiler, Qt 6 (`Widgets`), SIMDe und die OBS-Entwicklungsdateien (`libobs`, `obs-frontend-api`).

**1. Bau-Abhängigkeiten installieren (Ubuntu 24.04+ / Debian-basiert):**
```sh
sudo apt install build-essential cmake ninja-build git pkg-config \
                 qt6-base-dev libgl1-mesa-dev libsimde-dev libobs-dev
```
*(Stammt `obs-studio` aus `ppa:obsproject/obs-studio`, bringt es die Header bereits mit – `libobs-dev` dann weglassen. Fedora: `gcc-c++ cmake ninja-build qt6-qtbase-devel simde-devel obs-studio-devel`; Arch: siehe [`packaging/arch/PKGBUILD`](packaging/arch/PKGBUILD).)*

**2. Konfigurieren, bauen, alle 53 Tests ausführen & für deinen Benutzer installieren:**
```sh
git clone https://github.com/Avacon00/camera-fps-meter.git
cd camera-fps-meter
cmake --preset ubuntu-x86_64
cmake --build build_x86_64
ctest --test-dir build_x86_64 --output-on-failure
tools/install-user.sh
```
`tools/package-linux-user.sh` schnürt daraus dasselbe `.tar.xz`-Archiv wie auf der Release-Seite.

</details>

<details>
<summary><b>Unter Windows 10 / 11 bauen (Visual Studio 2022 + CMake)</b> – zum Aufklappen klicken</summary>

Benötigt (alles kostenlos):
- **[Visual Studio 2022 Community](https://visualstudio.microsoft.com/de/vs/community/)** mit der Workload **Desktopentwicklung mit C++** sowie unter *Einzelne Komponenten* dem **Windows 11 SDK (10.0.22621.0)** (auch unter Windows 10 Pflicht).
- **[CMake ≥ 3.28](https://cmake.org/download/)** (*Add CMake to the PATH* anhaken) und **[Git für Windows](https://git-scm.com/download/win)**.

OBS oder Qt musst du **nicht** selbst vorinstallieren: Das erste `cmake --preset windows-x64` lädt OBS 33.0.2 sowie vorgebaute `obs-deps` und Qt 6 (mit SHA-256-Prüfsummen aus `buildspec.json`) automatisch nach `.deps/`.

```powershell
git clone https://github.com/Avacon00/camera-fps-meter.git
cd camera-fps-meter
cmake --preset windows-x64
cmake --build --preset windows-x64
ctest --test-dir build_x64 -C RelWithDebInfo --output-on-failure
```

Nach `C:\ProgramData\obs-studio\plugins\camera-fps-meter\` installieren (PowerShell *als Administrator*, bei geschlossenem OBS):
```powershell
cmake --install build_x64 --config RelWithDebInfo
```

</details>

---

## Einschränkungen und Mithilfe

- **Auf echter Hardware getestet:** Linux (Pop!_OS 26.04, OBS 33.0.2) mit einer V4L2-USB-Webcam (MJPEG 1080p60) sowie die automatische Gegenprobe mit 6 Videoquellen.
- **In der CI gebaut & getestet, echte Hardware-Berichte gesucht:** Windows 10/11 in OBS 33, DirectShow-Kamera-Automatik an echten Windows-Webcams, Live-Einsatz unter Arch / CachyOS.
- **Noch nicht getestet:** HDMI-Capture-Cards (Elgato, AVerMedia …), spiegellose Kameras / DSLMs über HDMI oder USB, H.264-/HEVC-Kameraströme, PipeWire-Kameras, reine GPU-Quellen, macOS.

**Lust mitzuhelfen?** Probier das Plugin mit deiner Webcam, Capture Card oder unter Windows aus und [eröffne ein kurzes Issue](https://github.com/Avacon00/camera-fps-meter/issues) mit einem Screenshot des Docks (und einer CSV-Aufzeichnung, falls etwas ungewöhnlich aussieht) – echte Hardware-Rückmeldungen helfen auf dem Weg zu `1.0` am allermeisten!

## Lizenz

GPL-2.0-or-later, siehe [LICENSE](LICENSE). Entstanden aus dem [OBS-Plugin-Template](https://github.com/obsproject/obs-plugintemplate); die Modultests nutzen [doctest](https://github.com/doctest/doctest) (`MIT`, `tests/third_party`).
