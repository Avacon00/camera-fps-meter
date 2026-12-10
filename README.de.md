<div align="center">

# Camera FPS Meter

**Sieh live in OBS, wie viele Bilder deine Kamera *wirklich* liefert.**

[![Lizenz: GPL-2.0-or-later](https://img.shields.io/badge/Lizenz-GPL--2.0--or--later-blue.svg)](LICENSE)
![OBS Studio 33](https://img.shields.io/badge/OBS%20Studio-33-302E31)
![Linux](https://img.shields.io/badge/Linux-getestet-2ea44f)
![Windows](https://img.shields.io/badge/Windows%2010%2F11-ungetestete%20Beta-yellow)
![Stand](https://img.shields.io/badge/Stand-Beta%200.1.2--beta1-orange)

[English](README.md) · **Deutsch**

<table>
<tr>
<td align="center"><img src="docs/images/dock-ok-de.png" width="300" alt="Dock mit flüssigen 60 FPS"><br><sub>Flüssig: 60 neue Bilder pro Sekunde</sub></td>
<td align="center"><img src="docs/images/dock-drop-de.png" width="300" alt="Dock mit Einbruch auf 41 FPS und Meldung"><br><sub>Einbruch: OBS sagt 60, die Kamera liefert 41</sub></td>
</tr>
</table>

<sub>Beide Bilder zeigen das echte Dock, gerendert mit Aufzeichnungen einer 1080p60-USB-Webcam.</sub>

</div>

## Wozu das Ganze?

OBS zeigt **60 FPS**. Dein Stream ruckelt trotzdem. Was ist da los?

Viele Kameras fallen bei wenig Licht still auf **40 oder sogar 30 Bilder pro Sekunde**: Die Belichtungszeit wird länger als ein Bild, also lässt die Kamera Bilder aus. OBS zeigt weiter die *Ausgaberate* (60), und nichts sagt dir, dass die Kamera weniger Bilder liefert. Andere Quellen machen das Gegenteil: Sie **wiederholen** das letzte Bild, um die Rate aufzufüllen. Dann stecken hinter „60 FPS“ nur 30 echte.

**Camera FPS Meter** schaut sich jedes ankommende Bild an und sagt dir die Wahrheit:

<div align="center">
<img src="docs/images/delivered-vs-new.de.svg" width="720" alt="Drei Beispiele: gesunde Kamera, Quelle wiederholt Bilder, Kamera lässt Bilder weg">
</div>

- **Geliefert** – wie viele Bilder pro Sekunde von der Quelle ankommen.
- **Neu** – wie viele davon ein *neues* Bild enthalten. Wiederholte Bilder werden erkannt und nicht gezählt.

## Was du im Dock siehst

<table>
<tr>
<td width="330"><img src="docs/images/dock-automation-de.png" width="320" alt="Das Camera-FPS-Meter-Dock"></td>
<td valign="top">

1. **Ampel und Status** – grün (≥ 95 % vom Soll), gelb (≥ 75 %), darunter rot. Eine kurze Haltezeit verhindert Flackern an den Grenzen.
2. **Große Zahl** – neue Bilder pro Sekunde. Kann das Plugin Wiederholungen und neue Bilder nicht sicher trennen (z. B. bei einem völlig ruhigen Bild), zeigt es eine **Spanne oder ein „?“** statt zu raten.
3. **Soll / Geliefert / Neu** – das Soll ist standardmäßig die Ausgaberate von OBS. Wähle ein anderes oder drücke *Aktuellen Wert als Soll übernehmen*.
4. **Frame-Streifen** – die letzte Sekunde, ein Strich pro Takt: hoch = neu, kurz = Wiederholung, Umriss = Lücke.
5. **Verlauf** – die letzten 30 Sekunden, das Soll als gestrichelte Linie.
6. **Hinweis** – als *Vermutung* formuliert, nie als Tatsache. Er sagt auch, wenn alles in Ordnung ist.
7. **Kamera-Automatik** – ob Fokus, Belichtung und Weißabgleich manuell oder auf Automatik stehen (Linux: V4L2-Kameras; Windows: DirectShow-Kameras, siehe [Einschränkungen](#einschränkungen)).
8. **Bedienung** – Soll-Bildrate, gemessenen Wert übernehmen, **Messung komplett ausschalten**, CSV-Aufzeichnung starten.

</td>
</tr>
</table>

Das Dock folgt dem OBS-Theme – dunkel und hell:

<div align="center"><img src="docs/images/dock-ok-light-en.png" width="240" alt="Das Dock in einem hellen Theme (englische Beschriftung)"></div>

### Einbruch-Meldung

Fällt die Rate von „in Ordnung“ auf „unter dem Soll“, färbt sich der ganze Rahmen des Docks ein, und eine Meldung mit Uhrzeit bleibt stehen, bis du sie wegklickst. So merkst du es auch, wenn du gerade nicht hingeschaut hast.

### Belichtung: der übliche Verdächtige

Eine Kamera kann ein Bild nicht länger belichten, als zwischen zwei Bildern Zeit ist. Bei 60 FPS sind das **1000 ÷ 60 = 16,7 ms**. Ist die Belichtungszeit länger (manuell eingestellt oder bei wenig Licht von der Kamera-Automatik gewählt), fällt die Kamera auf 40 FPS oder weniger.

Unter Linux mit V4L2-Kameras liest das Plugin die Belichtungszeit (nur lesen) und vergleicht sie mit deinem Soll:

| Was das Plugin findet | Was es dir sagt |
|---|---|
| Manuelle Belichtung **länger** als ein Bild | „Belichtungszeit zu lang: 23,8 ms, erlaubt sind höchstens 16,7 ms“ |
| Manuelle Belichtung passt, Rate ist trotzdem niedrig | „Belichtungszeit ist nicht der Grund“ – schau auf Bildverarbeitung, USB, das Soll |
| Belichtung auf **Automatik** und Rate niedrig | Eine Vermutung: Die Kamera verlängert die Belichtung im Dunkeln selbst – stell sie auf manuell |
| Nicht lesbar (macOS, PipeWire, Capture Cards …) | Die allgemeine Vermutung „Belichtung zu lang“ |

Unter Windows liest das Plugin nur, ob Fokus, Belichtung und Weißabgleich auf Automatik oder manuell stehen. Die Belichtungszeit in Millisekunden zeigt es dort nicht: DirectShow liefert sie nur in Zweierpotenz-Stufen, zu grob, um zu sagen, ob sie zu deinem Soll passt. Der Hinweis „Belichtung steht auf Automatik“ kommt trotzdem.

### Ein echtes Beispiel

Gemessen mit einer 1080p60-USB-Webcam. Fokus, Belichtungsmodus und Weißabgleich standen auf manuell; geändert wurde nur die Belichtungszeit:

| Belichtungszeit | Neue Bilder pro Sekunde |
|---|---|
| 23,8 ms | **42** |
| 14,9 ms | **59,4** (Mittel über 58 s) |

Der Hinweis des Plugins sagte „etwa 24 ms“ – bevor wir die Einstellung angesehen hatten.

## Installation

Fertige Dateien hängen am [Release 0.1.2-beta1](https://github.com/Avacon00/camera-fps-meter/releases/tag/0.1.2-beta1). Du brauchst **OBS Studio 33 oder neuer** (64 Bit; OBS 32 und älter werden nicht unterstützt).

> **Kein Python, kein FFmpeg und keine Hintergrund-Skripte nötig.** Das Plugin ist eine einzige fertige Datei ohne Zusatzballast. Wähle unten dein System – jedem Download-Paket liegt ab dem nächsten Release zusätzlich eine leicht verständliche Offline-Anleitung (`ANLEITUNG-WINDOWS.txt` bzw. `ANLEITUNG-LINUX.txt`, Deutsch & Englisch) bei.

### 1. Windows 10 / 11

> ⚠️ **Ungetestete Beta.** Der Windows-Build kompiliert und besteht alle automatischen Tests in der CI, lief aber noch bei niemandem in OBS. Auch das Auslesen der Kamera-Automatik lief noch nicht an einer echten Kamera. Bitte [sag Bescheid](https://github.com/Avacon00/camera-fps-meter/issues), ob es bei dir funktioniert.

**Was du brauchst (auch auf einem komplett frisch installierten Windows):**
- **Windows 10 oder 11 (64 Bit)** und **OBS Studio 33+** (64 Bit).
- **Microsoft Visual C++ 2015–2022 Redistributable (x64):** Hast du OBS über den normalen OBS-Installer installiert, **ist sie bereits automatisch auf deinem PC**. Nur wenn du ein ganz frisches Windows hast *und* OBS lediglich als Portable-ZIP entpackt nutzt, installiere einmalig [`vc_redist.x64.exe` direkt von Microsoft](https://aka.ms/vs/17/release/vc_redist.x64.exe) (`install.bat` prüft das automatisch für dich).

**Schritt-für-Schritt-Installation:**
1. OBS Studio schließen.
2. `camera-fps-meter-0.1.2-windows-x64.zip` vom Release herunterladen.
3. **ZIP zuerst komplett entpacken:** Rechtsklick auf die ZIP-Datei im Windows-Explorer → **Alle extrahieren…** → **Extrahieren** *(Skripte nicht direkt in der ungeöffneten ZIP-Vorschau starten)*.
4. **Mit `install.bat` (im ZIP ab Version 0.1.3):** im entpackten Ordner **`install.bat` doppelt anklicken** und die Nachfrage nach Administratorrechten mit *Ja* bestätigen. Das Skript prüft automatisch, ob OBS geschlossen ist und ob die Visual-C++-Runtime vorhanden ist, und kopiert alles nach `C:\ProgramData\obs-studio\plugins\camera-fps-meter\`.
   **Manuelle Installation (auch für `0.1.2-beta1`):** oben in die Adresszeile des Windows-Explorers `C:\ProgramData\obs-studio\plugins` eintippen (`C:\ProgramData` ist standardmäßig versteckt) und den Ordner `camera-fps-meter` dort hineinlegen, sodass diese Datei existiert:
   ```
   C:\ProgramData\obs-studio\plugins\camera-fps-meter\bin\64bit\camera-fps-meter.dll
   ```
5. OBS starten, dann weiter mit [Erste Schritte](#erste-schritte).

**Deinstallieren:** OBS schließen und `uninstall.bat` doppelt anklicken (oder den Ordner `C:\ProgramData\obs-studio\plugins\camera-fps-meter` löschen).

Unter Windows zeigt das Dock Fokus, Belichtung und Weißabgleich (Automatik oder manuell) von DirectShow-Kameras. Das Auslesen ist neu und lief noch nie an einer echten Kamera; die Belichtungszeit in ms gibt es nur unter Linux. Alles andere funktioniert gleich.

### 2. Ubuntu / Pop!_OS / Debian / Linux Mint

**Was du brauchst:**
- **OBS Studio 33+** als **natives Paket der Distribution** (`apt` bzw. offizielles PPA `ppa:obsproject/obs-studio`) auf x86_64, Qt ≥ 6.4, glibc ≥ 2.34.
- **Kein Flatpak-OBS** aus dem App-Store / Pop!_Shop nutzen: Flatpak sperrt OBS in eine Sandbox ein, die normale Plugins ignoriert. Weitere Runtimes oder Python brauchst du nicht – das normale `obs-studio`-Paket zieht Qt 6 automatisch mit.

**Weg A – Empfohlen (für dein Benutzerkonto, ohne Root/`sudo`):**
1. `camera-fps-meter-0.1.2-linux-x86_64.tar.xz` vom Release herunterladen.
2. Entpacken und das Installationsskript starten (prüft automatisch auf Flatpak, OBS-Version und Systembibliotheken):
   ```sh
   tar xJf camera-fps-meter-0.1.2-linux-x86_64.tar.xz
   cd camera-fps-meter-0.1.2-linux-x86_64
   ./install.sh
   ```
   Das kopiert das Plugin nach `~/.local/share/obs-studio/plugins/camera-fps-meter/`.
3. OBS neu starten, dann weiter mit [Erste Schritte](#erste-schritte).
4. **Deinstallieren:** `./uninstall.sh` oder `rm -rf ~/.local/share/obs-studio/plugins/camera-fps-meter`

> Der alte Ort `~/.config/obs-studio/plugins/<Name>/bin/64bit` gilt in OBS 33 als *Legacy* und funktioniert in einer späteren Version nicht mehr. Nimm den Pfad oben.

**Weg B – Systemweites `.deb`-Paket:**
```sh
sudo apt install ./camera-fps-meter-*-x86_64-linux-gnu.deb
```
*(Hinweis: In `0.1.2-beta1` verlangt das `.deb` noch die `t64`-Qt-Paketnamen von Ubuntu 24.04 und scheitert unter Ubuntu/Pop!_OS 26.04 – dort bis `0.1.3` Weg A nutzen; auf `main` ist das bereits behoben.)*

### 3. Arch Linux / CachyOS / Manjaro / EndeavourOS

> ⚠️ **Auf einem echten Arch / CachyOS bisher ungetestet** – Pfade und Binärkompatibilität sind geprüft, [gib gerne kurz Rückmeldung](https://github.com/Avacon00/camera-fps-meter/issues), wie es bei dir läuft.

**Was du brauchst (auch auf einem ganz frischen Arch / CachyOS):**
- Natives **OBS Studio 33+** über `pacman` (**nicht Flatpak**):
  ```sh
  sudo pacman -S obs-studio
  ```
  Damit werden `qt6-base` und alle nötigen Bibliotheken automatisch mitinstalliert – keine Zusatz-Runtimes nötig.

**Weg A – Schnellstart mit dem fertigen `.tar.xz` (ohne `sudo`):**
```sh
tar xJf camera-fps-meter-0.1.2-linux-x86_64.tar.xz
cd camera-fps-meter-0.1.2-linux-x86_64
./install.sh
```
Installiert nach `~/.local/share/obs-studio/plugins/camera-fps-meter/` und prüft per `ldd`, ob alle Bibliotheken vorhanden sind.

**Weg B – Sauber als natives `pacman`-Paket über `PKGBUILD` ([packaging/arch/PKGBUILD](packaging/arch/PKGBUILD)):**
```sh
sudo pacman -S --needed base-devel git cmake ninja simde obs-studio qt6-base
git clone https://github.com/Avacon00/camera-fps-meter.git
cd camera-fps-meter/packaging/arch
makepkg -si
```
Baut das Plugin, führt alle 53 automatischen Tests aus und installiert sauber über `pacman` nach `/usr/lib/obs-modules/plugins/` (jederzeit entfernbar mit `sudo pacman -R camera-fps-meter`).

### Erste Schritte

1. Rechtsklick auf die Kameraquelle → **Filter** → **Audio-/Videofilter** → **+** → **Camera FPS Meter**.
2. Dock über das Menü **Docks** → *Camera FPS Meter* öffnen.

**Filter oder Dock erscheinen nicht?** Unter **Hilfe → Protokolldateien → Aktuelles Protokoll anzeigen** nach Zeilen mit `camera-fps-meter` suchen. Sie zeigen, ob OBS das Plugin gefunden und geladen hat – bitte in einen Fehlerbericht mit hineinkopieren.

## Bauen

Das brauchst du nur, wenn du am Code arbeiten willst oder die fertige Datei auf deinem System nicht läuft.

### Linux

Getestet unter Ubuntu 24.04. Nötig sind CMake ≥ 3.28, Ninja, ein C++17-Compiler, Qt 6 (Widgets), SIMDe und die Entwicklungsdateien von OBS (`libobs`, `obs-frontend-api`).

**1. Bau-Abhängigkeiten installieren** (Ubuntu 24.04 / Debian-basiert):

```sh
sudo apt install build-essential cmake ninja-build git pkg-config \
                 qt6-base-dev libgl1-mesa-dev libsimde-dev libobs-dev
```

- Hast du OBS aus dem offiziellen PPA (`ppa:obsproject/obs-studio`) installiert, enthält dessen Paket `obs-studio` die Entwicklungsdateien schon – dann `libobs-dev` weglassen.
- Ein Plugin, das gegen ältere OBS-Header gebaut wurde (z. B. OBS 30 aus dem Ubuntu-Archiv), läuft auch in neueren OBS-Versionen. Umgekehrt nicht.
- Andere Distributionen (nicht getestet, Paketnamen können abweichen): Fedora `gcc-c++ cmake ninja-build qt6-qtbase-devel simde-devel obs-studio-devel`, Arch `base-devel cmake ninja qt6-base simde obs-studio`.

**2. Bauen, testen, installieren:**

```sh
git clone https://github.com/Avacon00/camera-fps-meter.git
cd camera-fps-meter
cmake --preset ubuntu-x86_64
cmake --build build_x86_64
ctest --test-dir build_x86_64        # automatische Tests
tools/install-user.sh                # kopiert nach ~/.local/share/obs-studio/plugins/camera-fps-meter
```

`tools/package-linux-user.sh` packt den Build in dasselbe `.tar.xz` wie auf der Release-Seite.

### Windows 10/11

Nötig (alles kostenlos):

| Werkzeug | Hinweis |
|---|---|
| [Visual Studio 2022](https://visualstudio.microsoft.com/de/vs/community/) (Community reicht) | Im Installer die Workload **Desktopentwicklung mit C++** wählen und unter *Einzelne Komponenten* **Windows 11 SDK (10.0.22621.0)** – dieses SDK ist Pflicht, auch unter Windows 10. |
| [CMake](https://cmake.org/download/) ≥ 3.28 | Bei der Installation *Add CMake to the PATH* anhaken. |
| [Git für Windows](https://git-scm.com/download/win) | |

OBS, Qt und andere Bibliotheken musst du **nicht** selbst installieren: Das erste `cmake --preset` lädt den Quelltext von OBS 33.0.2 und die passenden vorgebauten Abhängigkeiten (Versionen und Prüfsummen in `buildspec.json`) in den Ordner `.deps` und baut `libobs`. Das dauert einmalig 10–30 Minuten und braucht einige GB Platz; spätere Builds gehen schnell.

In einem normalen **PowerShell**-Fenster:

```powershell
git clone https://github.com/Avacon00/camera-fps-meter.git
cd camera-fps-meter
cmake --preset windows-x64
cmake --build --preset windows-x64
ctest --test-dir build_x64 -C RelWithDebInfo     # automatische Tests
```

**Installieren** – in einer PowerShell, die *als Administrator* gestartet wurde, bei geschlossenem OBS:

```powershell
cmake --install build_x64 --config RelWithDebInfo
```

Das installiert nach `C:\ProgramData\obs-studio\plugins\camera-fps-meter\`, an dieselbe Stelle wie das ZIP.

**Häufige Probleme**

- *„… but no Windows SDK with that version was found“* → dieses SDK über den Visual Studio Installer nachinstallieren (siehe Tabelle).
- *„Could not create named generator Visual Studio 17 2022“* → die C++-Workload von Visual Studio 2022 fehlt.
- *Download-Fehler beim ersten `cmake --preset`* → Internetverbindung/Proxy prüfen, den Ordner `.deps` löschen und erneut starten.

## So funktioniert es

<div align="center">
<img src="docs/images/how-it-works.de.svg" width="720" alt="Ablauf: Kamera, OBS-Quelle, Filter Camera FPS Meter, Messkern, Dock / CSV / Log">
</div>

- Der Filter sitzt auf der Kameraquelle und vergleicht ein kleines **Helligkeitsraster (96 × 54 Punkte)** jedes Bildes mit dem vorigen. Er verändert das Video nie.
- Bilder mit zu geringem Unterschied zählen als **Wiederholung**. Die Schwelle ist keine feste Zahl: Sie wird aus den Daten der laufenden Kamera gelernt (das Rauschen ist von Kamera zu Kamera sehr verschieden). Trennen die Daten nicht sauber, sagt das Plugin **unsicher**.
- Zeitbasis ist die **Ankunftszeit** (nicht der Zeitstempel der Quelle), weil Zeitstempel nicht bei jeder Kamera verlässlich sind.
- Der Messkern ist reines C++ ohne OBS-Abhängigkeit und hat automatische Tests, auch mit echten Aufnahmen.
- Kosten: etwa **10 µs pro Bild** in OBS (grob 0,06 % eines CPU-Kerns bei 60 FPS). Das Auslesen der Kamera-Automatik läuft in einem Hintergrund-Thread, alle 15 Sekunden.

### Stimmen die Zahlen?

`tools/gegenprobe.py` ist eine unabhängige Gegenprobe. Sie spielt Videos mit **bekannter Wahrheit** in einer getrennten OBS-Instanz ab und vergleicht:

| Testquelle (geliefert / neu) | Das Plugin sagt | Urteil |
|---|---|---|
| 60 / 60 | 60,0 / 60,0 | ✅ |
| 60 / 30 (30 FPS auf 60 wiederholt) | 60,0 / 30,0 | ✅ |
| 60 / 24 (24 FPS auf 60 wiederholt) | 60,0 / 24,0 | ✅ |
| 60 / 30 mit Rauschen in jedem Bild | 60,0 / 30,0 | ✅ |
| 40 / 40 | 40,0 / 40,0 | ✅ |
| 60 / 60, aber fast stehendes Bild | „unsicher“, Spanne 0–60 (enthält die Wahrheit) | ✅ ehrlich |

Das sind Dateiquellen. Capture Cards, spiegellose Kameras, H.264/HEVC und PipeWire-Kameras sind **noch nicht getestet**.

## FAQ

**Verändert es mein Video oder bringt Verzögerung?** Nein. Der Filter liest nur einige tausend Pixel und gibt das Bild unverändert zurück. Mit dem Knopf *Messung ausschalten* (oder der Filtereinstellung) tut er gar nichts mehr.

**Welche Quellen gehen?** Quellen, die Bilder asynchron liefern: Kameras und Capture Cards. Nicht Spiel- oder Bildschirmaufnahme.

**Warum „unsicher“ statt einer Zahl?** Ändert sich das Bild kaum, lässt sich ein wiederholtes Bild nicht von einem neuen unterscheiden. Eine erfundene Zahl wäre schlimmer als keine.

**Geht es mit OBS auf Englisch?** Ja. Das Dock gibt es auf Deutsch und Englisch und folgt der OBS-Sprache.

**Wohin gehen meine Daten?** Nirgendwohin. Alles bleibt auf deinem Rechner. CSV-Aufzeichnungen entstehen nur, wenn du *Aufzeichnung starten* drückst (Linux: `~/.config/obs-studio/plugin_config/camera-fps-meter/recordings/`, Windows: `%APPDATA%\obs-studio\plugin_config\camera-fps-meter\recordings\`).

## Einschränkungen

- **Zuerst Linux.** Getestet unter Pop!_OS mit OBS 33.0.2 und einer V4L2-Webcam (MJPEG, 1080p60). **Windows 10/11 ist eine ungetestete Beta: es kompiliert und besteht die automatischen Tests in der CI, lief aber noch nicht in OBS** (das Auslesen der Kamera-Automatik unter Windows lief noch nie an einer echten Kamera). macOS ist ungetestet und wird in der CI nicht gebaut.
- Fokus, Belichtung und Weißabgleich lassen sich bei V4L2-Kameras (Linux) und DirectShow-Kameras (Windows, an echter Hardware ungetestet; die Belichtungszeit in ms nur unter Linux) auslesen. Capture Cards und Kameras ohne diese Steuerung zeigen nur den allgemeinen Hinweis.
- Noch nicht getestet: Capture Cards, DSLM über HDMI, H.264/HEVC-Quellen, PipeWire-Kameras, GPU-Bilder.

## Mithilfe gesucht

Am meisten hilft: **Probier es mit deiner eigenen Hardware aus** und eröffne ein Issue mit dem, was du siehst – besonders Capture Cards (Elgato und andere), spiegellose Kameras mit sauberem HDMI und Windows. Eine CSV-Aufzeichnung aus dem Dock und ein Screenshot vom Dock sind ein perfekter Fehlerbericht.

## Lizenz

GPL-2.0-or-later, siehe [LICENSE](LICENSE). Entstanden aus dem [OBS-Plugin-Template](https://github.com/obsproject/obs-plugintemplate). Das Testgerüst [doctest](https://github.com/doctest/doctest) liegt unter der MIT-Lizenz bei (`tests/third_party`).
