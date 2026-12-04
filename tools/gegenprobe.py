#!/usr/bin/env python3
"""Gegenprobe des Plugins mit Testvideos, deren Wahrheit bekannt ist (Linux).

Erzeugt Testvideos (MJPEG wie bei der Webcam), startet eine ZWEITE, getrennte OBS-Instanz mit eigener
Konfiguration in einem Temp-Ordner (die normale OBS-Sitzung und ihre Szenen bleiben unberührt), lässt das
Plugin jede Datei messen und vergleicht Anzeige und Wahrheit. Beendet nur den selbst gestarteten OBS.

Aufruf:  python3 tools/gegenprobe.py [--plugin build_x86_64/rundir/RelWithDebInfo/camera-fps-meter.so]
Benötigt: ffmpeg, obs (Paket). Das Testfenster erscheint kurz auf dem Bildschirm.
Ausgabe: Tabelle; Exit-Code 1, wenn eine Abweichung über der Toleranz liegt.
"""
import argparse, json, os, pathlib, re, shutil, statistics as st, subprocess, sys, tempfile, time, uuid
from collections import Counter, defaultdict

PROJEKT = pathlib.Path(__file__).resolve().parent.parent
LEVEL = 553648130
# name: (ffmpeg-Eingang, Filterkette, wahr geliefert, wahr neu, erlaubter Status oder None, Toleranz FPS)
FAELLE = {
    "A_60neu": ("testsrc2=size=1280x720:rate=60", "noise=alls=2:allf=t", 60, 60, None, 1.0),
    "B_30in60_exakt": ("testsrc2=size=1280x720:rate=30", "fps=60", 60, 30, None, 1.0),
    "C_24in60_exakt": ("testsrc2=size=1280x720:rate=24", "fps=60", 60, 24, None, 1.0),
    "D_30in60_rauschen": ("testsrc2=size=1280x720:rate=30", "fps=60,noise=alls=1:allf=t", 60, 30, None, 1.0),
    "F_40neu": ("testsrc2=size=1280x720:rate=40", "noise=alls=2:allf=t", 40, 40, None, 1.0),
    # Ruhiges Bild: neu nicht sicher bestimmbar, "unsicher" ist die richtige Antwort, die Spanne muss die Wahrheit enthalten
    "E_still_rauschen": ("gradients=size=1280x720:rate=60:speed=0.0001", "noise=alls=2:allf=t", 60, 60, "unsicher", 1.0),
}
ZEILE = re.compile(r"\[camera-fps-meter\] \[([^\]]+)\] geliefert ([\d.]+) \(Zeitstempel der Quelle: ([^)]*)\) \| "
                   r"neu ([\d.]+)(?: bis ([\d.]+))? \[([^\]]+)\] \| größter Abstand (\d+) ms \| (\w+) (\d+x\d+) \| Messzeit (\d+) us")


def quelle(name, local_file):
    return {"prev_ver": LEVEL, "name": name, "uuid": str(uuid.uuid4()), "id": "ffmpeg_source", "versioned_id": "ffmpeg_source",
            "settings": {"local_file": str(local_file), "is_local_file": True, "looping": True, "restart_on_activate": True,
                         "close_when_inactive": False, "hw_decode": False, "clear_on_media_end": False},
            "mixers": 0, "sync": 0, "flags": 0, "volume": 1.0, "balance": 0.5, "enabled": True, "muted": True,
            "hotkeys": {}, "private_settings": {},
            "filters": [{"prev_ver": LEVEL, "name": "Camera FPS Meter", "uuid": str(uuid.uuid4()), "id": "camera_fps_meter_filter",
                         "versioned_id": "camera_fps_meter_filter", "settings": {"log_enabled": True}, "mixers": 0, "sync": 0,
                         "flags": 0, "volume": 1.0, "balance": 0.5, "enabled": True, "muted": False, "hotkeys": {},
                         "private_settings": {}}]}


def konfig(wurzel, clips, plugin):
    cfg = wurzel / "cfg" / "obs-studio"
    (cfg / "basic/profiles/Test").mkdir(parents=True)
    (cfg / "basic/scenes").mkdir(parents=True)
    pdir = cfg / "plugins/camera-fps-meter"
    (pdir / "bin/64bit").mkdir(parents=True)
    (pdir / "data/locale").mkdir(parents=True)
    shutil.copy(plugin, pdir / "bin/64bit/camera-fps-meter.so")
    for f in (PROJEKT / "data/locale").glob("*.ini"):
        shutil.copy(f, pdir / "data/locale" / f.name)
    (cfg / "global.ini").write_text(f"[General]\nMaxLogs=5\nLastVersion={LEVEL}\nPre33.0Migrated=true\nFirstRun=true\n\n"
                                    "[Basic]\nProfile=Test\nProfileDir=Test\nSceneCollection=Test\nSceneCollectionFile=Test\n\n[Video]\nRenderer=OpenGL\n")
    (cfg / "user.ini").write_text("[General]\nFirstRun=true\nConfirmOnExit=false\n\n[BasicWindow]\nSideDocks=false\n")
    (cfg / "basic/profiles/Test/basic.ini").write_text("[General]\nName=Test\n\n[Video]\nBaseCX=1280\nBaseCY=720\nOutputCX=1280\n"
                                                      "OutputCY=720\nFPSType=0\nFPSCommon=60\n\n[Output]\nMode=Simple\n\n[Audio]\nSampleRate=48000\nChannelSetup=Stereo\n")
    quellen, items = [], []
    for i, (name, datei) in enumerate(clips.items()):
        q = quelle(name, datei)
        quellen.append(q)
        items.append({"name": name, "source_uuid": q["uuid"], "visible": True, "locked": False, "rot": 0.0,
                      "pos": {"x": float((i % 3) * 420), "y": float((i // 3) * 240)}, "scale": {"x": 0.32, "y": 0.32}, "align": 5,
                      "bounds_type": 0, "bounds_align": 0, "bounds": {"x": 0.0, "y": 0.0}, "crop_left": 0, "crop_top": 0,
                      "crop_right": 0, "crop_bottom": 0, "id": i + 1, "group_item_backup": False, "scale_filter": "disable",
                      "blend_method": "default", "blend_type": "normal", "private_settings": {}})
    quellen.append({"prev_ver": LEVEL, "name": "Test", "uuid": str(uuid.uuid4()), "id": "scene", "versioned_id": "scene",
                    "settings": {"id_counter": len(items), "custom_size": False, "items": items}, "mixers": 0, "sync": 0, "flags": 0,
                    "volume": 1.0, "balance": 0.5, "enabled": True, "muted": False, "hotkeys": {"OBSBasic.SelectScene": []},
                    "private_settings": {}})
    (cfg / "basic/scenes/Test.json").write_text(json.dumps({"current_scene": "Test", "current_program_scene": "Test",
        "scene_order": [{"name": "Test"}], "name": "Test", "sources": quellen, "groups": [], "quick_transitions": [], "transitions": [],
        "saved_projectors": [], "current_transition": "Cut", "transition_duration": 300, "preview_locked": False,
        "scaling_enabled": False, "scaling_level": -8, "scaling_off_x": 0.0, "scaling_off_y": 0.0, "modules": {}}, indent=1))


def main():
    a = argparse.ArgumentParser()
    a.add_argument("--plugin", default=str(PROJEKT / "build_x86_64/rundir/RelWithDebInfo/camera-fps-meter.so"))
    a.add_argument("--sekunden", type=int, default=40, help="Messdauer in OBS")
    a.add_argument("--behalten", action="store_true", help="Temp-Ordner nicht löschen")
    args = a.parse_args()
    if not pathlib.Path(args.plugin).is_file():
        sys.exit("Plugin nicht gefunden: " + args.plugin)
    wurzel = pathlib.Path(tempfile.mkdtemp(prefix="cfm-gegenprobe-"))
    clips = {}
    try:
        print("Erzeuge Testvideos ...")
        prozesse = []
        for name, (quelle_, kette, *_rest) in FAELLE.items():
            datei = wurzel / f"{name}.avi"
            clips[name] = datei
            prozesse.append(subprocess.Popen(["ffmpeg", "-v", "error", "-f", "lavfi", "-i", quelle_, "-vf", kette, "-c:v", "mjpeg",
                                              "-q:v", "3", "-pix_fmt", "yuvj422p", "-an", "-t", "35", "-y", str(datei)]))
        for p in prozesse:
            if p.wait() != 0:
                sys.exit("ffmpeg fehlgeschlagen")
        konfig(wurzel, clips, args.plugin)
        env = dict(os.environ, XDG_CONFIG_HOME=str(wurzel / "cfg"))
        logdatei = wurzel / "obs-ausgabe.log"
        print(f"Starte getrennte OBS-Instanz, messe {args.sekunden} Sekunden ...")
        with open(logdatei, "w") as out:
            obs = subprocess.Popen(["obs", "--multi", "--profile", "Test", "--collection", "Test", "--disable-shutdown-check",
                                    "--minimize-to-tray"], env=env, stdout=out, stderr=subprocess.STDOUT, start_new_session=True)
            try:
                time.sleep(args.sekunden)
            finally:
                obs.terminate()  # nur der selbst gestartete Prozess
                try:
                    obs.wait(60)
                except subprocess.TimeoutExpired:
                    obs.kill()
        daten = defaultdict(list)
        for zeile in logdatei.read_text(errors="replace").splitlines():
            m = ZEILE.search(zeile)
            if m:
                daten[m[1]].append(m.groups())
        fehler = 0
        print(f"\n{'Quelle':19} {'Wahrheit g/n':>12} | {'geliefert':>9} | {'neu':>16} | Status / Format / µs je Bild")
        for name, (_q, _k, wg, wn, status, tol) in FAELLE.items():
            zeilen = daten.get(name, [])[6:]
            if len(zeilen) < 5:
                print(f"{name:19} zu wenige Messzeilen ({len(zeilen)})")
                fehler += 1
                continue
            g = st.mean(float(z[1]) for z in zeilen)
            lo = st.mean(float(z[3]) for z in zeilen)
            hi = st.mean(float(z[4] or z[3]) for z in zeilen)
            stat = Counter(z[5] for z in zeilen).most_common(1)[0][0]
            ok = abs(g - wg) <= tol
            if status:
                ok = ok and stat.startswith(status) and lo - tol <= wn <= hi + tol
                neu_text = f"{lo:.0f} bis {hi:.0f}"
            else:
                ok = ok and abs(lo - wn) <= tol
                neu_text = f"{lo:.1f}"
            fehler += not ok
            print(f"{name:19} {wg:>6}/{wn:<5} | {g:9.1f} | {neu_text:>16} | {stat} / {zeilen[0][7]} / {st.mean(float(z[9]) for z in zeilen):.0f}  {'OK' if ok else 'ABWEICHUNG'}")
        sys.exit(1 if fehler else 0)
    finally:
        if args.behalten:
            print("Temp-Ordner behalten:", wurzel)
        else:
            shutil.rmtree(wurzel, ignore_errors=True)


if __name__ == "__main__":
    main()
