"""NodeMCU-Simulator: Firmware eines NodeMCU-Projekts (ESP8266) unter Windows ausfuehren.

    python simulate.py C:\\GIT\\garage [Optionen]

Ablauf: CodeGenerator des Projekts ausfuehren, Sketch nach %TEMP%\\nodemcu-sim\\<projekt> kopieren,
mit g++ gegen die Nachbauten in core\\ und libraries\\ bauen und sketch.exe starten.
"""
import argparse
import os
import shutil
import subprocess
import sys
import time
from pathlib import Path

from generator.build import BuildError, build
from generator.labels import write_labels_file
from generator.project import Project, ProjectError

EXIT_RESTART = 3
EXIT_PORT = 2

BOARD_PINS = {"D0": 16, "D1": 5, "D2": 4, "D3": 0, "D4": 2, "D5": 14, "D6": 12, "D7": 13, "D8": 15,
              "D9": 3, "D10": 1, "RX": 3, "TX": 1, "SD2": 9, "SD3": 10}


def info(msg):
    print("\x1b[36m[nodemcu-sim]\x1b[0m " + msg, flush=True)


def error(msg):
    print("\x1b[31m[nodemcu-sim] " + msg + "\x1b[0m", flush=True)


def gpio_of(name):
    if isinstance(name, int):
        return name
    s = str(name).strip().upper()
    if s in BOARD_PINS:
        return BOARD_PINS[s]
    if s.startswith("GPIO"):
        s = s[4:]
    return int(s) if s.isdigit() else None


def run_codegen(project):
    gen = project.root / "CodeGenerator" / "main.py"
    if not gen.is_file():
        return
    info("CodeGenerator: %s" % gen)
    try:
        r = subprocess.run([sys.executable, "main.py"], cwd=gen.parent, capture_output=True, text=True,
                           encoding="utf-8", errors="replace", timeout=120)
    except subprocess.TimeoutExpired:
        error("CodeGenerator laeuft laenger als 120 s, wird uebersprungen")
        return
    out = (r.stdout + r.stderr).strip()
    if out:
        print(out)
    if r.returncode != 0:
        error("CodeGenerator fehlgeschlagen (Code %d), baue mit den vorhandenen Dateien weiter" % r.returncode)


def write_init_file(project, path):
    """Startwerte aus nodemcu-sim.json fuer sketch.exe (pin/sensor-Zeilen, siehe core/sim.cpp)."""
    lines = []
    for board, cfg in (project.config.get("pins") or {}).items():
        gpio = gpio_of(board)
        if gpio is None or not isinstance(cfg, dict) or "initial" not in cfg:
            continue
        lines.append("pin %d %s" % (gpio, "1" if cfg["initial"] else "0"))
    if "analog" in project.config:
        lines.append("analog %d" % int(project.config["analog"]))
    counter = {}
    for s in project.config.get("sensors") or []:
        typ = str(s.get("type", "ds18b20")).lower()
        idx = counter.get(typ, 0)
        counter[typ] = idx + 1
        name = s.get("name") or (typ if idx == 0 else "%s_%d" % (typ, idx))
        gpio = gpio_of(s.get("pin", -1))
        lines.append("sensor %s %s %d %.3f %d" % (name, typ, -1 if gpio is None else gpio,
                                                  float(s.get("initial", 25.0)), 0 if s.get("connected") is False else 1))
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def main():
    if os.name == "nt":
        os.system("")   # ANSI-Farben in der Windows-Konsole einschalten
    try:
        sys.stdout.reconfigure(errors="replace")
    except AttributeError:
        pass

    ap = argparse.ArgumentParser(description="NodeMCU-Firmware ohne Hardware unter Windows ausfuehren")
    ap.add_argument("project", help="Projektordner, z.B. C:\\GIT\\garage")
    ap.add_argument("--web-port", type=int, default=8080, help="Port fuer das Webinterface des Projekts (Standard 8080)")
    ap.add_argument("--ui-port", type=int, default=8090, help="Port fuer die NodeMCU-Oberflaeche (Standard 8090)")
    ap.add_argument("--offline", action="store_true", help="keine Verbindungen nach aussen, nur localhost")
    ap.add_argument("--reset-eeprom", action="store_true", help="gespeicherte Einstellungen des Projekts loeschen")
    ap.add_argument("--no-generate", action="store_true", help="CodeGenerator des Projekts nicht ausfuehren")
    ap.add_argument("--keep-build", action="store_true", help="Temp-Verzeichnis nach dem Beenden nicht loeschen")
    ap.add_argument("--build-only", action="store_true", help="nur sketch.exe bauen, nicht starten")
    ap.add_argument("--verbose", action="store_true", help="Compiler-Aufrufe anzeigen")
    args = ap.parse_args()

    try:
        project = Project(args.project)
    except ProjectError as e:
        error(str(e))
        return 1

    info("Projekt: %s  (Sketch: %s)" % (project.display_name, project.sketch_dir))
    if not args.no_generate:
        run_codegen(project)

    build_dir = Path(os.environ.get("TEMP", Path.home())) / "nodemcu-sim" / project.name
    # Ordner und Datei legt sketch.exe selbst an (siehe cache_dir() in generator/build.py)
    eeprom = Path(os.environ.get("LOCALAPPDATA", Path.home())) / "nodemcu-sim" / project.name / "eeprom.bin"

    info("Build: %s" % build_dir)
    t0 = time.time()
    try:
        exe = build(project, build_dir, verbose=args.verbose)
    except (BuildError, ProjectError) as e:
        error(str(e))
        return 1
    info("sketch.exe gebaut in %.1f s" % (time.time() - t0))

    if args.build_only:
        info("fertig: %s" % exe)
        return 0

    state = build_dir / "state.txt"
    if state.exists():
        state.unlink()
    init = build_dir / "init.txt"
    write_init_file(project, init)
    labels = build_dir / "labels.txt"
    found = write_labels_file(list(project.ino_files) + project.sources(), labels)
    if found:
        info("Pin-Beschriftungen aus Kommentaren: %d" % len(found))

    env = dict(os.environ)
    env.update({
        "NODEMCU_SIM_NAME": project.display_name,
        "NODEMCU_SIM_WEB_PORT": str(args.web_port),
        "NODEMCU_SIM_UI_PORT": str(args.ui_port),
        "NODEMCU_SIM_OFFLINE": "1" if args.offline else "0",
        "NODEMCU_SIM_EEPROM": str(eeprom),
        "NODEMCU_SIM_STATE": str(state),
        "NODEMCU_SIM_INIT": str(init),
        "NODEMCU_SIM_CONFIG": str(project.config_file) if project.config_file else "",
        "NODEMCU_SIM_LABELS": str(labels),
        "NODEMCU_SIM_LAUNCHER": "1",
        "NODEMCU_SIM_RESET_EEPROM": "1" if args.reset_eeprom else "0",
    })

    info("Webinterface:       http://localhost:%d" % args.web_port)
    info("NodeMCU-Oberflaeche: http://localhost:%d" % args.ui_port)
    info("Beenden mit Strg+C")

    restarts = 0
    code = 0
    try:
        while True:
            env["NODEMCU_SIM_RESTARTS"] = str(restarts)
            proc = subprocess.Popen([str(exe)], env=env, cwd=str(build_dir))
            try:
                code = proc.wait()
            except KeyboardInterrupt:
                try:
                    proc.wait(timeout=2)
                except (subprocess.TimeoutExpired, KeyboardInterrupt):
                    proc.kill()
                raise
            if code == EXIT_RESTART:
                restarts += 1
                env["NODEMCU_SIM_RESET_EEPROM"] = "0"
                continue
            if code == EXIT_PORT:
                error("Port belegt, siehe Meldung oben")
            elif code != 0:
                error("sketch.exe beendet mit Code %d (0x%08X)" % (code, code & 0xFFFFFFFF))
            break
    except KeyboardInterrupt:
        info("beendet")
        code = 0
    finally:
        if not args.keep_build:
            for _ in range(10):
                try:
                    shutil.rmtree(build_dir)
                    break
                except FileNotFoundError:
                    break
                except OSError:
                    time.sleep(0.3)
    return 0 if code in (0, EXIT_RESTART) else 1


if __name__ == "__main__":
    sys.exit(main())
