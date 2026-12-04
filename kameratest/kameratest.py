#!/usr/bin/env python3
"""Kameratest für das Projekt "Camera FPS Meter" (Linux).

Nimmt kurz mit der Webcam auf und zählt:
  - wie viele Bilder pro Sekunde ankommen ("geliefert"),
  - wie viele davon wirklich neuen Inhalt haben ("neu").

Aufruf:   python3 kameratest.py hell
          python3 kameratest.py dunkel
Benötigt: sudo apt install ffmpeg v4l-utils
Es wird nichts an den Kamera-Einstellungen verändert.
"""

import argparse
import datetime
import math
import operator
import pathlib
import platform
import re
import shutil
import subprocess
import sys
import tempfile
import threading

BREITE, HOEHE = 240, 135          # Raster: einzelne Bildpunkte, nicht gemittelt
PIXEL = BREITE * HOEHE
RAUSCHGRENZE = 0.5                # darüber gilt ein Unterschied nie als Wiederholung
EINSTELLUNGEN = (
    "auto_exposure",
    "exposure_time_absolute",
    "exposure_dynamic_framerate",
    "gain",
)


def lauf(befehl, timeout=30):
    """Befehl ausführen; gibt (Erfolg, Ausgabe) zurück, wirft nie."""
    try:
        p = subprocess.run(befehl, capture_output=True, text=True,
                           errors="replace", timeout=timeout)
    except (OSError, subprocess.TimeoutExpired) as fehler:
        return False, str(fehler)
    return p.returncode == 0, (p.stdout + p.stderr).strip()


def finde_kamera(suchwort):
    ok, text = lauf(["v4l2-ctl", "--list-devices"])
    treffer, aktiv = [], False
    for zeile in text.splitlines():
        if zeile and not zeile[0].isspace():
            aktiv = suchwort.lower() in zeile.lower()
        elif aktiv and zeile.strip().startswith("/dev/video"):
            treffer.append(zeile.strip())
    if not treffer:
        sys.exit(f"Keine Kamera mit '{suchwort}' gefunden.\n\n{text}\n\n"
                 "Gerät selbst angeben: --geraet /dev/video0")
    return treffer[0]


def systeminfo(geraet):
    zeilen = []
    try:
        for z in pathlib.Path("/etc/os-release").read_text().splitlines():
            if z.startswith("PRETTY_NAME="):
                zeilen.append("System: " + z.split("=", 1)[1].strip('"'))
    except OSError:
        pass
    zeilen.append("Kernel: " + platform.release())
    if shutil.which("flatpak"):
        ok, text = lauf(["flatpak", "info", "com.obsproject.Studio"])
        m = re.search(r"Version:\s*(\S+)", text)
        zeilen.append("OBS (Flatpak): " + (m.group(1) if ok and m else "nicht gefunden"))
    if shutil.which("dpkg-query"):
        ok, text = lauf(["dpkg-query", "-W", "-f=${Version}", "obs-studio"])
        zeilen.append("OBS (Paket): " + (text if ok and text else "nicht gefunden"))
    # USB-Geschwindigkeit: vom Video-Knoten im sysfs nach oben suchen
    knoten = pathlib.Path("/sys/class/video4linux") / pathlib.Path(geraet).resolve().name / "device"
    try:
        pfad = knoten.resolve()
        for ordner in (pfad, pfad.parent):
            if (ordner / "speed").is_file():
                zeilen.append(f"USB-Geschwindigkeit: {(ordner / 'speed').read_text().strip()} Mbit/s")
                break
    except OSError:
        pass
    return zeilen


def lies_einstellungen(geraet):
    werte = []
    for name in EINSTELLUNGEN:
        ok, text = lauf(["v4l2-ctl", "-d", geraet, f"--get-ctrl={name}"], timeout=5)
        if ok and ":" in text:
            werte.append(f"{name}={text.split(':', 1)[1].strip()}")
    return ", ".join(werte) or "keine lesbar"


def aufnehmen(args, geraet, ziel):
    befehl = ["ffmpeg", "-hide_banner", "-nostdin", "-f", "v4l2",
              "-input_format", args.format, "-video_size", args.groesse,
              "-framerate", str(args.fps), "-i", geraet,
              "-t", str(args.dauer), "-c", "copy", "-y", str(ziel)]
    verlauf, stopp = [], threading.Event()

    def beobachten():
        sekunde = 0
        while not stopp.is_set():
            verlauf.append(f"  ca. Sekunde {sekunde:2d}: {lies_einstellungen(geraet)}")
            sekunde += 2
            stopp.wait(2)

    faden = threading.Thread(target=beobachten, daemon=True)
    print(f"Aufnahme läuft {args.dauer} Sekunden ... Hand oder Stoppuhr im Bild bewegen.")
    faden.start()
    ok, text = lauf(befehl, timeout=args.dauer + 30)
    stopp.set()
    faden.join(timeout=10)
    if not ok or not ziel.exists():
        sys.exit("Aufnahme fehlgeschlagen. Ist OBS (oder ein anderes Programm mit "
                 "Kamerazugriff) geschlossen?\n\n" + text[-2000:])
    ffmpeg_zeilen = [z.strip() for z in text.splitlines()
                     if "Video:" in z or "driver changed" in z]
    return ffmpeg_zeilen, verlauf


def lies_pakete(datei):
    """Zeitstempel und Prüfsumme jedes angekommenen Bildes."""
    ok, text = lauf(["ffmpeg", "-v", "error", "-i", str(datei), "-map", "0:v:0",
                     "-c", "copy", "-f", "framemd5", "-"], timeout=300)
    zeitbasis, pakete = None, []
    for z in text.splitlines():
        if z.startswith("#tb 0:"):
            zaehler, nenner = z.split(":", 1)[1].strip().split("/")
            zeitbasis = int(zaehler) / int(nenner)
        elif z and z[0].isdigit():
            teile = [t.strip() for t in z.split(",")]
            if len(teile) >= 6:
                pakete.append((int(teile[2]) * zeitbasis, teile[5]))
    if len(pakete) < 10:
        sys.exit("Zu wenige Bilder in der Aufnahme.\n" + text[-2000:])
    return pakete


def unterschiede(datei):
    """Mittlerer Helligkeitsunterschied jedes dekodierten Bildes zum vorherigen."""
    befehl = ["ffmpeg", "-v", "error", "-i", str(datei), "-map", "0:v:0",
              "-vf", f"scale={BREITE}:{HOEHE}:flags=neighbor,format=gray",
              "-fps_mode", "passthrough", "-f", "rawvideo", "-"]
    werte, vorher, anzahl = [], None, 0
    with tempfile.TemporaryFile() as meldungen:
        p = subprocess.Popen(befehl, stdout=subprocess.PIPE, stderr=meldungen)
        while True:
            bild = p.stdout.read(PIXEL)
            if len(bild) < PIXEL:
                break
            anzahl += 1
            if vorher is not None:
                werte.append(sum(map(abs, map(operator.sub, bild, vorher))) / PIXEL)
            vorher = bild
        p.wait()
    return anzahl, werte


def quantil(sortiert, q):
    return sortiert[min(len(sortiert) - 1, int(q * len(sortiert)))]


def trennschwelle(werte):
    """Sucht zwei getrennte Gruppen (Wiederholung / neu).

    Gibt (Schwelle, sicher) zurück. Schwelle ist None, wenn es keine Lücke gibt.
    "sicher" heißt: große Lücke und die untere Gruppe liegt unter dem Rauschen.
    """
    positiv = sorted(w for w in werte if w > 0)
    if len(positiv) < 20:
        return None, False
    logs = [math.log10(w + 0.001) for w in positiv]
    gesamt, n = sum(logs), len(logs)
    links, bestes, schnitt = 0.0, -1.0, None
    for i in range(1, n):
        links += logs[i - 1]
        abstand = (links / i - (gesamt - links) / (n - i)) ** 2
        guete = i * (n - i) * abstand
        if guete > bestes:
            bestes, schnitt = guete, i
    unten, oben = positiv[:schnitt], positiv[schnitt:]
    if min(len(unten), len(oben)) < 0.03 * n:
        return None, False
    hoch_unten, tief_oben = quantil(unten, 0.95), quantil(oben, 0.05)
    if tief_oben <= 2 * hoch_unten:
        return None, False
    sicher = hoch_unten < RAUSCHGRENZE and tief_oben > 3 * hoch_unten
    return math.sqrt(hoch_unten * tief_oben), sicher


def auswerten(datei):
    pakete = lies_pakete(datei)
    dekodiert, werte = unterschiede(datei)
    zeiten = [t for t, _ in pakete]
    dauer = zeiten[-1] - zeiten[0]
    geliefert = (len(pakete) - 1) / dauer
    bytegleich = [False] + [pakete[i][1] == pakete[i - 1][1] for i in range(1, len(pakete))]
    passt = dekodiert == len(pakete)
    schwelle, sicher = trennschwelle(werte)
    grenze = schwelle if sicher else 0.0
    # wiederholt[i] gehört zum dekodierten Bild i
    wiederholt = [False] + [w <= grenze for w in werte]
    neu = sum(1 for w in werte if w > grenze) / dauer
    abstaende = [zeiten[i] - zeiten[i - 1] for i in range(1, len(zeiten))]

    b = [f"Dauer: {dauer:.1f} s",
         f"Angekommene Bilder: {len(pakete)}  (dekodiert: {dekodiert})",
         f"GELIEFERT: {geliefert:.1f} FPS",
         f"Byte-gleiche Wiederholungen: {sum(bytegleich)}",
         f"Wiederholungen mit identischem Inhalt: {sum(1 for w in werte if w == 0)}"]
    if sicher:
        b.append(f"NEU: {neu:.1f} FPS  (geschätzt; Wiederholungen bis Unterschied {schwelle:.3f})")
    elif schwelle is not None:
        weniger = sum(1 for w in werte if w > schwelle) / dauer
        b.append(f"NEU: UNSICHER, zwischen {weniger:.1f} und {neu:.1f} FPS  "
                 f"(zwei Gruppen, Grenze {schwelle:.3f}; Wiederholung oder nur ruhiges Bild?)")
    else:
        b.append(f"NEU: {neu:.1f} FPS  (nur völlig identische Bilder abgezogen; "
                 "keine zweite Gruppe gefunden)")
    if not passt:
        b.append("Hinweis: Nicht jedes Bild ließ sich dekodieren, NEU ist deshalb unsicher.")
    b.append(f"Abstand zwischen zwei Bildern: Mitte {quantil(sorted(abstaende), 0.5) * 1000:.1f} ms, "
             f"größter {max(abstaende) * 1000:.1f} ms")
    s = sorted(werte)
    b.append("Unterschied zum Vorbild (Helligkeitsstufen): " + ", ".join(
        f"{int(q * 100)} % <= {quantil(s, q):.3f}" for q in (0.05, 0.25, 0.5, 0.75, 0.95)))
    b.append("")
    b.append("Je Sekunde (geliefert / neu):")
    for sek in range(int(dauer)):
        auswahl = [i for i, t in enumerate(zeiten) if sek <= t - zeiten[0] < sek + 1]
        n_neu = sum(1 for i in auswahl if i < len(wiederholt) and not wiederholt[i])
        b.append(f"  {sek:2d}: {len(auswahl):3d} / {n_neu:3d}" if passt else f"  {sek:2d}: {len(auswahl):3d} / ?")

    csv = ["bild;zeit_s;byte_gleich;unterschied;als_wiederholung_gezaehlt"]
    for i, t in enumerate(zeiten):
        if passt:
            u = "" if i == 0 else f"{werte[i - 1]:.5f}"
            w = str(int(wiederholt[i]))
        else:
            u = w = ""
        csv.append(f"{i};{t - zeiten[0]:.6f};{int(bytegleich[i])};{u};{w}")
    return b, csv


def main():
    a = argparse.ArgumentParser(description="Kameratest: gelieferte und neue Bilder zählen")
    a.add_argument("name", help="Bezeichnung des Durchlaufs, z. B. hell oder dunkel")
    a.add_argument("--geraet", help="z. B. /dev/video0 (sonst wird die EMEET gesucht)")
    a.add_argument("--suche", default="EMEET", help="Teil des Kameranamens")
    a.add_argument("--format", default="mjpeg", help="mjpeg oder yuyv422")
    a.add_argument("--groesse", default="1920x1080")
    a.add_argument("--fps", type=int, default=60)
    a.add_argument("--dauer", type=int, default=20, help="Sekunden")
    a.add_argument("--video-behalten", action="store_true", help="Aufnahme nicht löschen")
    a.add_argument("--datei", help="vorhandene Videodatei auswerten statt aufzunehmen")
    args = a.parse_args()

    if not shutil.which("ffmpeg") or (not args.datei and not shutil.which("v4l2-ctl")):
        sys.exit("Bitte zuerst installieren: sudo apt install ffmpeg v4l-utils")

    stempel = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
    name = re.sub(r"[^A-Za-z0-9_-]", "_", args.name)
    ordner = pathlib.Path("kameratest-ergebnisse") / f"{name}-{stempel}"
    ordner.mkdir(parents=True)
    bericht = [f"Kameratest '{args.name}' vom {stempel}", ""]

    if args.datei:
        datei = pathlib.Path(args.datei)
        ende = []
    else:
        geraet = args.geraet or finde_kamera(args.suche)
        datei = ordner / "aufnahme.nut"
        bericht += systeminfo(geraet)
        bericht += [f"Gerät: {geraet}",
                    f"Angefordert: {args.format} {args.groesse} {args.fps} FPS", ""]
        ffmpeg_zeilen, verlauf = aufnehmen(args, geraet, datei)
        bericht += ["Von ffmpeg gemeldet:"] + ["  " + z for z in ffmpeg_zeilen] + [""]
        ende = ["", "Kamera-Einstellungen während der Aufnahme (gemeldete Werte):"] + verlauf
        for titel, option in (("Alle Einstellungen", "--list-ctrls-menus"),
                              ("Alle Formate", "--list-formats-ext")):
            ende += ["", f"--- {titel} ---", lauf(["v4l2-ctl", "-d", geraet, option])[1]]

    print("Werte aus ...")
    ergebnis, csv = auswerten(datei)
    (ordner / "bericht.txt").write_text("\n".join(bericht + ergebnis + ende) + "\n", encoding="utf-8")
    (ordner / "bilder.csv").write_text("\n".join(csv) + "\n", encoding="utf-8")
    if not args.datei and not args.video_behalten:
        datei.unlink()

    print("\n" + "\n".join(ergebnis[:8]))
    print(f"\nGespeichert in: {ordner}/  (bericht.txt und bilder.csv)")


if __name__ == "__main__":
    main()
